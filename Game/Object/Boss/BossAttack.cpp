#include "Boss.h"
#include "Engine/Utility/Easing/Easing.h"
#include <algorithm>
#include <cmath>
#include <numbers>

using namespace NemoEngine;

void Boss::BeginFistRaise() {
	if (!playerTransform_) {
		return;
	}

	fistAttackPhase_ = FistAttackPhase::kRaise;
	attackingHandIndex_ = nextAttackHandIndex_;
	nextAttackHandIndex_ = (nextAttackHandIndex_ + 1) % kHandCount;
	BossHands::Hand& attackingHand = hands_.GetHand(attackingHandIndex_);
	attackingHand.isReturning = false;
	fistAttackTimer_ = 0.0f;
	fistStartPosition_ = attackingHand.transform.translate;
	attackingHand.attackCollider.SetEnabled(false);
	isFistTargetMarkerVisible_ = false;
}

NodeState Boss::UpdateFistAttack() {
	if (!playerTransform_) {
		StopFistAttack();
		return NodeState::Failure;
	}

	const float attackWaitMultiplier = phaseIndex_ >= 2 ? kPhase3AttackWaitTimeMultiplier : 1.0f;

	if (fistAttackPhase_ == FistAttackPhase::kInactive) {
		BeginFistRaise();
	}

	BossHands::Hand& attackingHand = hands_.GetHand(attackingHandIndex_);
	Transform& fistTransform = attackingHand.transform;
	Collider& fistCollider = attackingHand.attackCollider;

	fistAttackTimer_ += GetDeltaTime();
	switch (fistAttackPhase_) {
	case FistAttackPhase::kRaise:
	{
		const float t = std::clamp(fistAttackTimer_ / (std::max)(kFistRaiseTime, 0.01f), 0.0f, 1.0f);
		Vector3 targetPosition = playerTransform_->translate;
		targetPosition.y += kFistRaiseHeight;
		fistTransform.translate = fistStartPosition_ + (targetPosition - fistStartPosition_) * t;
		// 拳側を下へ向け、持ち上げから叩きつけまで同じ向きを保つ。
		SmoothHandRotation(fistTransform, QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, -0.5f * std::numbers::pi_v<float>));

		fistTargetMarkerPosition_ = playerTransform_->translate;
		fistTargetMarkerPosition_.y = 0.03f;
		isFistTargetMarkerVisible_ = t >= 0.35f;

		if (t >= 1.0f) {
			// ここで落下地点を固定する。以後プレイヤーは移動して回避できる。
			fistAttackPhase_ = FistAttackPhase::kLockOn;
			fistAttackTimer_ = 0.0f;
			fistStartPosition_ = fistTransform.translate;
			fistSlamTarget_ = fistTargetMarkerPosition_;
			fistSlamTarget_.y = kFistRadius;
		}

		break;
	}

	case FistAttackPhase::kLockOn:
	{
		const float t = std::clamp(fistAttackTimer_ / (std::max)(kFistLockOnTime, 0.01f), 0.0f, 1.0f);
		const float shakeAngle = fistAttackTimer_ * kFistShakeFrequency;
		fistTransform.translate = fistStartPosition_;
		fistTransform.translate.x += std::sin(shakeAngle) * kFistShakeAmplitude;
		fistTransform.translate.z += std::cos(shakeAngle * 1.37f) * kFistShakeAmplitude;
		SmoothHandRotation(fistTransform, QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, -0.5f * std::numbers::pi_v<float>));
		isFistTargetMarkerVisible_ = true;
		if (t >= 1.0f) {
			fistAttackPhase_ = FistAttackPhase::kSlam;
			fistAttackTimer_ = 0.0f;
			fistStartPosition_ = fistTransform.translate;
		}

		break;
	}

	case FistAttackPhase::kSlam:
	{
		const float t = std::clamp(fistAttackTimer_ / (std::max)(kFistSlamTime, 0.01f), 0.0f, 1.0f);
		const float fallProgress = Ease::InQuad(t);
		fistTransform.translate = fistStartPosition_ + (fistSlamTarget_ - fistStartPosition_) * fallProgress;
		SmoothHandRotation(fistTransform, QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, -0.5f * std::numbers::pi_v<float>));
		fistCollider.SetEnabled(t >= 0.55f);

		if (t >= 1.0f) {
			fistAttackPhase_ = FistAttackPhase::kImpactWait;
			fistAttackTimer_ = 0.0f;
			SoundPlay(*slamSe_, kSlamSeVolume, false);
			fistCollider.SetEnabled(false);
			isFistTargetMarkerVisible_ = false;
			// 第二形態から通常の叩きつけにも衝撃波を追加する。
			if (phaseIndex_ >= 1) {
				shockWaveRequestPosition_ = fistSlamTarget_;
				isShockWaveRequested_ = true;
			}
		}

		break;
	}

	case FistAttackPhase::kImpactWait:
		// 着地位置に残して、叩きつけた重さを見せてから戻す。
		fistTransform.translate = fistSlamTarget_;
		SmoothHandRotation(fistTransform, QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, -0.5f * std::numbers::pi_v<float>));
		fistCollider.SetEnabled(false);
		if (fistAttackTimer_ >= kFistImpactWaitTime * attackWaitMultiplier) {
			fistAttackPhase_ = FistAttackPhase::kCooldown;
			fistAttackTimer_ = 0.0f;
			StartHandReturn(attackingHandIndex_);
		}

		break;
	case FistAttackPhase::kCooldown:
		fistCollider.SetEnabled(false);
		if (fistAttackTimer_ >= kFistCooldownTime * attackWaitMultiplier) {
			fistAttackPhase_ = FistAttackPhase::kInactive;
			attackIntervalTimer_ = kAttackInterval;
			return NodeState::Success;
		}

		break;
	default:
		break;
	}

	UpdateFistColliders();
	return NodeState::Running;
}

void Boss::BeginRocketPunch() {
	if (!playerTransform_) {
		return;
	}

	rocketPunchPhase_ = RocketPunchPhase::kLower;
	attackingHandIndex_ = nextAttackHandIndex_;
	nextAttackHandIndex_ = (nextAttackHandIndex_ + 1) % kHandCount;
	BossHands::Hand& attackingHand = hands_.GetHand(attackingHandIndex_);
	attackingHand.isReturning = false;
	fistAttackTimer_ = 0.0f;
	fistStartPosition_ = attackingHand.transform.translate;

	rocketPunchChargePosition_ = GetRocketPunchChargePosition();
	attackingHand.attackCollider.SetEnabled(false);
	isFistTargetMarkerVisible_ = false;
	isRocketPunchTelegraphVisible_ = false;
}

NodeState Boss::UpdateRocketPunch() {
	if (!playerTransform_) {
		StopFistAttack();
		return NodeState::Failure;
	}

	const float attackWaitMultiplier = phaseIndex_ >= 2 ? kPhase3AttackWaitTimeMultiplier : 1.0f;

	if (rocketPunchPhase_ == RocketPunchPhase::kInactive && debugRunningAction_ < 0) {
		Vector3 toPlayer = playerTransform_->translate - worldTransform_.translate;
		toPlayer.y = 0.0f;
		const float playerDistance = Vector3Math::Length(toPlayer);
		const float orbitAttackRange = kOrbitHandRadius + kFistRadius;
		const bool isInsideOrbitRange = playerDistance <= orbitAttackRange;
		const bool isOutsideRocketRange = playerDistance > kRocketPunchTravelDistance;
		if (isInsideOrbitRange || isOutsideRocketRange) {
			comboCount_ = 0;
			return NodeState::Failure;
		}

	}

	if (rocketPunchPhase_ == RocketPunchPhase::kInactive) {
		BeginRocketPunch();
	}

	BossHands::Hand& attackingHand = hands_.GetHand(attackingHandIndex_);
	Transform& fistTransform = attackingHand.transform;
	Collider& fistCollider = attackingHand.attackCollider;
	fistAttackTimer_ += GetDeltaTime();
	switch (rocketPunchPhase_) {
	case RocketPunchPhase::kLower:
	{
		const float t = std::clamp(fistAttackTimer_ / (std::max)(kRocketPunchLowerTime, 0.01f), 0.0f, 1.0f);
		rocketPunchChargePosition_ = GetRocketPunchChargePosition();
		fistTransform.translate = Vector3Math::Lerp(fistStartPosition_, rocketPunchChargePosition_, t);
		SmoothHandRotation(fistTransform, GetHandIdleRotation(attackingHandIndex_));
		if (t >= 1.0f) {
			// 構え終わりのプレイヤー座標を保存する。以後は現在位置を追尾しない。
			rocketPunchLockedTargetPosition_ = playerTransform_->translate;
			rocketPunchLockedTargetPosition_.y = kFistRadius;
			rocketPunchDirection_ = rocketPunchLockedTargetPosition_ - rocketPunchChargePosition_;
			rocketPunchDirection_.y = 0.0f;
			rocketPunchDirection_ = Vector3Math::NormalizeWithFallback(rocketPunchDirection_, { 0.0f, 0.0f, 1.0f });

			rocketPunchTargetPosition_ = rocketPunchChargePosition_ + rocketPunchDirection_ * kRocketPunchTravelDistance;
			rocketPunchTargetPosition_.y = kFistRadius;
			rocketPunchTelegraphPosition_ = (rocketPunchChargePosition_ + rocketPunchTargetPosition_) * 0.5f;
			rocketPunchTelegraphPosition_.y = kRocketPunchTelegraphGroundHeight;
			attackTelegraphLength_ = kRocketPunchTravelDistance;
			isRocketPunchTelegraphVisible_ = true;
			rocketPunchPhase_ = RocketPunchPhase::kCharge;
			fistAttackTimer_ = 0.0f;
		}

		break;
	}

	case RocketPunchPhase::kCharge:
	{
		// 保存した地点を狙い続ける。ボスが動いた場合は、手から保存地点への角度だけ更新する。
		const float t = std::clamp(fistAttackTimer_ / (std::max)(kRocketPunchChargeTime, 0.01f), 0.0f, 1.0f);
		const float shake = std::sin(fistAttackTimer_ * kFistShakeFrequency) * kRocketPunchChargeShake;
		rocketPunchChargePosition_ = GetRocketPunchChargePosition();
		rocketPunchDirection_ = rocketPunchLockedTargetPosition_ - rocketPunchChargePosition_;
		rocketPunchDirection_.y = 0.0f;
		rocketPunchDirection_ = Vector3Math::NormalizeWithFallback(rocketPunchDirection_, { 0.0f, 0.0f, 1.0f });
		rocketPunchTargetPosition_ = rocketPunchChargePosition_ + rocketPunchDirection_ * kRocketPunchTravelDistance;
		rocketPunchTargetPosition_.y = kFistRadius;
		rocketPunchTelegraphPosition_ = (rocketPunchChargePosition_ + rocketPunchTargetPosition_) * 0.5f;
		rocketPunchTelegraphPosition_.y = kRocketPunchTelegraphGroundHeight;
		attackTelegraphLength_ = kRocketPunchTravelDistance;
		fistTransform.translate = rocketPunchChargePosition_;
		fistTransform.translate.y += shake;
		SmoothHandRotation(fistTransform, GetHandFacingRotation(rocketPunchDirection_));
		if (t >= 1.0f) {
			isRocketPunchTelegraphVisible_ = false;
			rocketPunchPhase_ = RocketPunchPhase::kLaunch;
			fistAttackTimer_ = 0.0f;
			SoundPlay(*rocketPunchSe_, kRocketPunchSeVolume, false);
		}

		break;
	}

	case RocketPunchPhase::kLaunch:
	{
		isRocketPunchTelegraphVisible_ = false;
		const float t = std::clamp(fistAttackTimer_ / (std::max)(kRocketPunchLaunchTime, 0.01f), 0.0f, 1.0f);
		fistTransform.translate = Vector3Math::Lerp(rocketPunchChargePosition_, rocketPunchTargetPosition_, Ease::InQuad(t));
		SmoothHandRotation(fistTransform, GetHandFacingRotation(rocketPunchDirection_));
		fistCollider.SetEnabled(true);
		if (t >= 1.0f) {
			fistCollider.SetEnabled(false);
			rocketPunchPhase_ = RocketPunchPhase::kImpactWait;
			fistAttackTimer_ = 0.0f;
		}

		break;
	}

	case RocketPunchPhase::kImpactWait:
		// 突進した位置に少し残して、勢いよく突き抜けた感を見せる。
		fistTransform.translate = rocketPunchTargetPosition_;
		SmoothHandRotation(fistTransform, GetHandFacingRotation(rocketPunchDirection_));
		fistCollider.SetEnabled(false);
		if (fistAttackTimer_ >= kRocketPunchImpactWaitTime * attackWaitMultiplier) {
			rocketPunchPhase_ = RocketPunchPhase::kCooldown;
			fistAttackTimer_ = 0.0f;
			StartHandReturn(attackingHandIndex_);
		}

		break;
	case RocketPunchPhase::kCooldown:
		fistCollider.SetEnabled(false);
		// 次の攻撃に移らず、突き抜けた手が定位置へ戻り切ってから完了する。
		if (fistAttackTimer_ >= kRocketPunchCooldownTime * attackWaitMultiplier && !attackingHand.isReturning) {
			rocketPunchPhase_ = RocketPunchPhase::kInactive;
			attackIntervalTimer_ = kAttackInterval;
			return NodeState::Success;
		}

		break;
	default:
		break;
	}

	UpdateFistColliders();
	return NodeState::Running;
}

//=============連続攻撃=============

NodeState Boss::UpdateAlternatingSlam() {
	if (phaseIndex_ < 2 && debugRunningAction_ < 0) {
		return NodeState::Failure;
	}

	if (comboCount_ == 0) {
		comboCount_ = kAlternatingSlamCount;
	}

	const NodeState result = UpdateFistAttack();
	if (result != NodeState::Success) {
		return result;
	}

	--comboCount_;
	if (comboCount_ > 0) {
		attackIntervalTimer_ = 0.0f;
		return NodeState::Running;
	}

	return NodeState::Success;
}

NodeState Boss::UpdateDoubleRocketPunch() {
	if (phaseIndex_ < 2 && debugRunningAction_ < 0) {
		return NodeState::Failure;
	}

	if (comboCount_ == 0) {
		comboCount_ = kDoubleRocketCount;
	}

	const NodeState result = UpdateRocketPunch();
	if (result != NodeState::Success) {
		return result;
	}

	--comboCount_;
	if (comboCount_ > 0) {
		attackIntervalTimer_ = 0.0f;
		return NodeState::Running;
	}

	return NodeState::Success;
}

NodeState Boss::UpdatePincerAttack() {
	if (phaseIndex_ < 2 && debugRunningAction_ < 0) {
		return NodeState::Failure;
	}

	return UpdateScriptedAttack(static_cast<int32_t>(ScriptedAttackType::kPincer));
}

NodeState Boss::UpdateTripleShockWave() {
	if (phaseIndex_ < 3 && debugRunningAction_ < 0) {
		return NodeState::Failure;
	}

	return UpdateScriptedAttack(static_cast<int32_t>(ScriptedAttackType::kTripleShockWave));
}

NodeState Boss::UpdateOrbitHandsAttack() {
	if (!playerTransform_) {
		return NodeState::Failure;
	}

	if (phaseIndex_ < 1 && debugRunningAction_ < 0) {
		return NodeState::Failure;
	}

	if (scriptedAttackType_ == ScriptedAttackType::kNone && debugRunningAction_ < 0) {
		Vector3 toPlayer = playerTransform_->translate - worldTransform_.translate;
		toPlayer.y = 0.0f;
		const float orbitAttackRange = kOrbitHandRadius + kFistRadius;
		if (Vector3Math::Length(toPlayer) > orbitAttackRange) {
			return NodeState::Failure;
		}

	}

	return UpdateScriptedAttack(static_cast<int32_t>(ScriptedAttackType::kOrbitHands));
}

//=============両手攻撃=============

void Boss::BeginScriptedAttack(int32_t attackType) {
	scriptedAttackType_ = static_cast<ScriptedAttackType>(attackType);
	scriptedAttackPhase_ = ScriptedAttackPhase::kPrepare;
	scriptedAttackTimer_ = 0.0f;
	scriptedCount_ = 0;
	isOrbitTelegraphVisible_ = false;
	for (size_t i = 0; i < kHandCount; ++i) {
		hands_.GetHand(i).isReturning = false;
		hands_.GetHand(i).attackCollider.SetEnabled(false);
		scriptedStartTransforms_[i] = hands_.GetHand(i).transform;
	}

	scriptedTarget_ = playerTransform_ ? playerTransform_->translate : worldTransform_.translate;
	scriptedTarget_.y = kFistRadius;
	scriptedDirection_ = scriptedTarget_ - worldTransform_.translate;
	scriptedDirection_.y = 0.0f;
	scriptedDirection_ = Vector3Math::NormalizeWithFallback(scriptedDirection_, { 0.0f, 0.0f, 1.0f });

}

NodeState Boss::UpdateScriptedAttack(int32_t attackType) {
	if (!playerTransform_) {
		StopFistAttack();
		return NodeState::Failure;
	}

	const ScriptedAttackType requestedType = static_cast<ScriptedAttackType>(attackType);
	if (scriptedAttackType_ == ScriptedAttackType::kNone) {
		BeginScriptedAttack(attackType);
	}

	if (scriptedAttackType_ != requestedType) {
		return NodeState::Failure;
	}

	scriptedAttackTimer_ += GetDeltaTime();
	const Vector3 right = { scriptedDirection_.z, 0.0f, -scriptedDirection_.x };
	const float prepareTime = scriptedAttackType_ == ScriptedAttackType::kOrbitHands ? kOrbitHandLowerTime : kPatternPrepareTime;
	const float prepareT = std::clamp(scriptedAttackTimer_ / (std::max)(prepareTime, 0.01f), 0.0f, 1.0f);

	if (scriptedAttackPhase_ == ScriptedAttackPhase::kPrepare) {
		for (size_t i = 0; i < kHandCount; ++i) {
			Vector3 preparePosition = scriptedTarget_;
			const float side = i == 0 ? -1.0f : 1.0f;
			switch (scriptedAttackType_) {
			case ScriptedAttackType::kPincer:
				preparePosition += right * side * kPincerDistance + Vector3{ 0.0f, kPincerHeight, 0.0f };
				break;
			case ScriptedAttackType::kTripleShockWave:
				preparePosition = scriptedTarget_ + right * side * 1.6f + Vector3{ 0.0f, kFistRaiseHeight, 0.0f };
				break;
			case ScriptedAttackType::kOrbitHands:
			{
				// 左右それぞれの普段いる側から、円周上の攻撃開始位置へ下ろす。
				Vector3 outward = GetHandHomePosition(i) - displayTransform_.translate;
				outward.y = 0.0f;
				outward = Vector3Math::NormalizeWithFallback(outward, right * side);
				preparePosition = displayTransform_.translate + outward * kOrbitHandRadius;
				preparePosition.y = kFistRadius;
				break;
			}

			default:
				break;
			}

			hands_.GetHand(i).transform.translate = Vector3Math::Lerp(scriptedStartTransforms_[i].translate, preparePosition, Ease::OutCubic(prepareT));
			if (scriptedAttackType_ == ScriptedAttackType::kOrbitHands) {
				Vector3 radial = preparePosition - displayTransform_.translate;
				radial.y = 0.0f;
				const Vector3 tangent = { radial.z, 0.0f, -radial.x };
				SmoothHandRotation(hands_.GetHand(i).transform, GetHandFacingRotation(tangent));
			} else {
				SmoothHandRotation(hands_.GetHand(i).transform, GetHandFacingRotation(scriptedTarget_ - preparePosition));
			}
		}

		fistTargetMarkerPosition_ = scriptedTarget_;
		fistTargetMarkerPosition_.y = 0.03f;
		isFistTargetMarkerVisible_ = scriptedAttackType_ != ScriptedAttackType::kOrbitHands && scriptedAttackType_ != ScriptedAttackType::kPincer;
		isOrbitTelegraphVisible_ = scriptedAttackType_ == ScriptedAttackType::kOrbitHands;
		const float holdTime = scriptedAttackType_ == ScriptedAttackType::kPincer ? kPincerHoldTime : 0.0f;
		if (prepareT >= 1.0f && scriptedAttackTimer_ >= prepareTime + holdTime) {
			scriptedAttackPhase_ = scriptedAttackType_ == ScriptedAttackType::kOrbitHands ? ScriptedAttackPhase::kTelegraph : ScriptedAttackPhase::kAttack;
			scriptedAttackTimer_ = 0.0f;
			for (size_t i = 0; i < kHandCount; ++i) {
				scriptedStartTransforms_[i] = hands_.GetHand(i).transform;
			}

		}

		UpdateFistColliders();
		return NodeState::Running;
	}

	if (scriptedAttackPhase_ == ScriptedAttackPhase::kTelegraph) {
		// 予告中も円の中心と両手の開始位置はボスへ追従する。
		for (size_t i = 0; i < kHandCount; ++i) {
			Vector3 outward = GetHandHomePosition(i) - displayTransform_.translate;
			outward.y = 0.0f;
			outward = Vector3Math::NormalizeWithFallback(outward, { i == 0 ? -1.0f : 1.0f, 0.0f, 0.0f });
			BossHands::Hand& hand = hands_.GetHand(i);
			hand.transform.translate = displayTransform_.translate + outward * kOrbitHandRadius;
			hand.transform.translate.y = kFistRadius;
			const Vector3 tangent = { outward.z, 0.0f, -outward.x };
			SmoothHandRotation(hand.transform, GetHandFacingRotation(tangent));
			hand.attackCollider.SetEnabled(false);
		}

		isOrbitTelegraphVisible_ = true;
		if (scriptedAttackTimer_ >= kOrbitHandWarningTime) {
			scriptedAttackPhase_ = ScriptedAttackPhase::kAttack;
			scriptedAttackTimer_ = 0.0f;
			isOrbitTelegraphVisible_ = false;
		}

		UpdateFistColliders();
		return NodeState::Running;
	}

	if (scriptedAttackPhase_ == ScriptedAttackPhase::kAttack) {
		const float attackDuration = scriptedAttackType_ == ScriptedAttackType::kOrbitHands ? kOrbitHandTime : kPatternAttackTime;
		const float t = std::clamp(scriptedAttackTimer_ / (std::max)(attackDuration, 0.01f), 0.0f, 1.0f);
		for (size_t i = 0; i < kHandCount; ++i) {
			const float side = i == 0 ? -1.0f : 1.0f;
			Vector3 targetPosition = scriptedTarget_;
			switch (scriptedAttackType_) {
			case ScriptedAttackType::kPincer:
				targetPosition += right * side * 0.35f;
				hands_.GetHand(i).attackCollider.SetEnabled(t >= 0.35f);
				break;
			case ScriptedAttackType::kTripleShockWave:
				targetPosition += right * side * 1.6f;
				hands_.GetHand(i).attackCollider.SetEnabled(t >= 0.55f);
				break;
			case ScriptedAttackType::kOrbitHands:
			{
				Vector3 startRadial = GetHandHomePosition(i) - displayTransform_.translate;
				startRadial.y = 0.0f;
				startRadial = Vector3Math::NormalizeWithFallback(startRadial, { i == 0 ? -1.0f : 1.0f, 0.0f, 0.0f });
				const float angle = t * 2.0f * std::numbers::pi_v<float> * static_cast<float>(kOrbitHandRevolutions);
				const Quaternion orbitRotation = QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, angle);
				const Vector3 radial = QuaternionMath::RotateVector(orbitRotation, startRadial);
				targetPosition = displayTransform_.translate + radial * kOrbitHandRadius;
				targetPosition.y = kFistRadius;
				hands_.GetHand(i).transform.translate = targetPosition;
				const Vector3 tangent = { radial.z, 0.0f, -radial.x };
				SmoothHandRotation(hands_.GetHand(i).transform, GetHandFacingRotation(tangent));
				hands_.GetHand(i).attackCollider.SetEnabled(true);
				break;
			}

			default:
				break;
			}

			if (scriptedAttackType_ != ScriptedAttackType::kOrbitHands) {
				const float moveT = Ease::InQuad(t);
				hands_.GetHand(i).transform.translate = Vector3Math::Lerp(hands_.GetHand(i).transform.translate, targetPosition, moveT);
				SmoothHandRotation(hands_.GetHand(i).transform, GetHandFacingRotation(targetPosition - hands_.GetHand(i).transform.translate));
			}
		}

		if (t >= 1.0f) {
			for (size_t i = 0; i < kHandCount; ++i) {
				hands_.GetHand(i).attackCollider.SetEnabled(false);
			}

			if (scriptedAttackType_ == ScriptedAttackType::kTripleShockWave) {
				SoundPlay(*slamSe_, kSlamSeVolume, false);
				shockWaveRequestPosition_ = scriptedTarget_;
				isShockWaveRequested_ = true;
				scriptedCount_ = 1;
			}

			scriptedAttackPhase_ = ScriptedAttackPhase::kWait;
			scriptedAttackTimer_ = 0.0f;
		}

		UpdateFistColliders();
		return NodeState::Running;
	}

	if (scriptedAttackPhase_ == ScriptedAttackPhase::kWait) {
		if (scriptedAttackType_ == ScriptedAttackType::kTripleShockWave && scriptedCount_ < 3) {
			const float interval = (std::max)(kTripleShockWaveInterval, 0.01f);
			const float cycleStartTime = interval * static_cast<float>(scriptedCount_ - 1);
			const float cycleProgress = std::clamp((scriptedAttackTimer_ - cycleStartTime) / interval, 0.0f, 1.0f);
			const float raiseRatio = std::clamp(kTripleShockWaveRaiseRatio, 0.05f, 0.95f);
			float handHeight = 0.0f;
			if (cycleProgress < raiseRatio) {
				const float raiseT = cycleProgress / raiseRatio;
				handHeight = Ease::OutCubic(raiseT) * kTripleShockWaveHandHopHeight;
			} else {
				const float slamT = (cycleProgress - raiseRatio) / (1.0f - raiseRatio);
				handHeight = (1.0f - Ease::InCubic(slamT)) * kTripleShockWaveHandHopHeight;
			}

			for (size_t i = 0; i < kHandCount; ++i) {
				const float side = i == 0 ? -1.0f : 1.0f;
				hands_.GetHand(i).transform.translate = scriptedTarget_ + right * side * 1.6f;
				hands_.GetHand(i).transform.translate.y = kFistRadius + handHeight;
			}

			if (scriptedAttackTimer_ >= interval * static_cast<float>(scriptedCount_)) {
				SoundPlay(*slamSe_, kSlamSeVolume, false);
				shockWaveRequestPosition_ = scriptedTarget_;
				isShockWaveRequested_ = true;
				++scriptedCount_;
			}

			UpdateFistColliders();
		}

		const float waitTime = scriptedAttackType_ == ScriptedAttackType::kTripleShockWave ? kTripleShockWaveInterval * 3.0f : kPatternWaitTime;
		if (scriptedAttackTimer_ >= waitTime) {
			FinishScriptedAttack();
		}

		return NodeState::Running;
	}

	if (scriptedAttackPhase_ == ScriptedAttackPhase::kReturn) {
		if (!hands_.GetHand(0).isReturning && !hands_.GetHand(1).isReturning) {
			scriptedAttackType_ = ScriptedAttackType::kNone;
			attackIntervalTimer_ = kAttackInterval;
			return NodeState::Success;
		}

	}

	return NodeState::Running;
}

void Boss::FinishScriptedAttack() {
	isFistTargetMarkerVisible_ = false;
	isOrbitTelegraphVisible_ = false;
	for (size_t i = 0; i < kHandCount; ++i) {
		hands_.GetHand(i).attackCollider.SetEnabled(false);
	}

	StartHandReturn();
	scriptedAttackPhase_ = ScriptedAttackPhase::kReturn;
}

//=============打ち返せるコマ=============

void Boss::CancelKomaShotPreparation() {
	if (!isKomaShotPreparing_) {
		return;
	}

	isKomaShotPreparing_ = false;
	komaShotPrepareTimer_ = 0.0f;
	shotKomaIndex_ = kMaxKomaCount;
	isRocketPunchTelegraphVisible_ = false;
	isOrbitTelegraphVisible_ = false;
}

NodeState Boss::UpdateKomaShotAttack() {
	if ((phaseIndex_ < 2 && debugRunningAction_ < 0) || !playerTransform_ || GetStackedKomaCount() < 3) {
		CancelKomaShotPreparation();
		return NodeState::Failure;
	}

	if (!isKomaShotPreparing_ && shotKomaIndex_ < activeKomaCount_) {
		return NodeState::Failure;
	}

	if (isKomaShotPreparing_) {
		const bool isTargetValid = shotKomaIndex_ < kMaxKomaCount && shotKomaIndex_ < activeKomaCount_ && komaStates_[shotKomaIndex_] == KomaState::kStacked && isKomaVisible_[shotKomaIndex_];
		if (!isTargetValid) {
			CancelKomaShotPreparation();
			return NodeState::Failure;
		}

	} else {
		shotKomaIndex_ = GetLowestStackedKomaIndex();
		if (shotKomaIndex_ >= kMaxKomaCount || shotKomaIndex_ >= activeKomaCount_) {
			return NodeState::Failure;
		}

		isKomaShotPreparing_ = true;
		komaShotPrepareTimer_ = 0.0f;
		komaShotTarget_ = playerTransform_->translate;
		komaShotTarget_.y = komaTransforms_[shotKomaIndex_].translate.y;
		komaShotDirection_ = komaShotTarget_ - komaTransforms_[shotKomaIndex_].translate;
		komaShotDirection_.y = 0.0f;
		komaShotDirection_ = Vector3Math::NormalizeWithFallback(komaShotDirection_, { 0.0f, 0.0f, 1.0f });
	}

	komaShotPrepareTimer_ += GetDeltaTime();

	const float prepareDuration = (std::max)(kKomaShotPrepareTime, 0.01f);
	const float trackingEndTime = prepareDuration * std::clamp(kKomaShotTrackingRatio, 0.0f, 1.0f);
	if (komaShotPrepareTimer_ < trackingEndTime) {
		// 点滅が始まるまでは現在のプレイヤー位置を追い、点滅開始後は最後の位置を保持する。
		komaShotTarget_ = playerTransform_->translate;
		komaShotTarget_.y = komaTransforms_[shotKomaIndex_].translate.y;
	}

	Vector3 toLockedTarget = komaShotTarget_ - komaTransforms_[shotKomaIndex_].translate;
	toLockedTarget.y = 0.0f;
	komaShotDirection_ = Vector3Math::NormalizeWithFallback(toLockedTarget, komaShotDirection_);
	attackTelegraphLength_ = arenaRadius_ * 2.0f + kKomaDespawnDistance;
	rocketPunchDirection_ = komaShotDirection_;
	rocketPunchTelegraphPosition_ = komaTransforms_[shotKomaIndex_].translate + komaShotDirection_ * (attackTelegraphLength_ * 0.5f);
	rocketPunchTelegraphPosition_.y = kRocketPunchTelegraphGroundHeight;
	isRocketPunchTelegraphVisible_ = true;
	if (komaShotPrepareTimer_ < kKomaShotPrepareTime) {
		return NodeState::Running;
	}

	LaunchKoma(shotKomaIndex_, komaShotDirection_);
	SoundPlay(*komaShotSe_, kKomaShotSeVolume, false);
	komaVelocities_[shotKomaIndex_] = komaShotDirection_ * kKomaShotSpeed;
	komaColliders_[shotKomaIndex_].SetLayer(CollisionLayer_BossProjectile);
	komaColliders_[shotKomaIndex_].SetMask(CollisionLayer_PlayerHit | CollisionLayer_PlayerAttack);
	komaColliders_[shotKomaIndex_].SetEnabled(true);
	isShotKomaReflected_ = false;
	isKomaShotPreparing_ = false;
	isRocketPunchTelegraphVisible_ = false;
	attackIntervalTimer_ = kAttackInterval;
	return NodeState::Success;
}

void Boss::ReflectShotKoma(size_t index, const Vector3& attackDirection) {
	if (index >= activeKomaCount_ || isShotKomaReflected_) {
		return;
	}

	Vector3 reflectedDirection = attackDirection;
	reflectedDirection.y = 0.0f;
	reflectedDirection = Vector3Math::NormalizeWithFallback(reflectedDirection, -komaVelocities_[index]);

	Vector3 toBoss = worldTransform_.translate - komaTransforms_[index].translate;
	toBoss.y = 0.0f;
	if (Vector3Math::LengthSq(toBoss) > 0.0001f) {
		toBoss = Vector3Math::Normalize(toBoss);
		const float dot = std::clamp(Vector3Math::Dot(reflectedDirection, toBoss), -1.0f, 1.0f);
		const float angle = std::acos(dot);
		const float correctionAngle = kKomaReflectCorrectionAngle * std::numbers::pi_v<float> / 180.0f;
		if (angle <= correctionAngle) {
			reflectedDirection = toBoss;
		}

	}

	komaVelocities_[index] = reflectedDirection * kKomaReflectSpeed;
	SoundPlay(*hitKomaSe_, kHitKomaSeVolume, false);
	isShotKomaReflected_ = true;
	komaColliders_[index].SetLayer(CollisionLayer_PlayerAttack);
	komaColliders_[index].SetMask(CollisionLayer_BossBody);
	isAttackHit_ = true;
}

bool Boss::GetKomaShotSideDirection(const Collider* collider, const Vector3& playerPosition, Vector3& direction) const {
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		if (collider != &komaColliders_[i] || komaStates_[i] != KomaState::kLaunched) {
			continue;
		}

		Vector3 travelDirection = komaVelocities_[i];
		travelDirection.y = 0.0f;
		travelDirection = Vector3Math::NormalizeWithFallback(travelDirection, { 0.0f, 0.0f, 1.0f });
		Vector3 sideDirection = { travelDirection.z, 0.0f, -travelDirection.x };
		Vector3 toPlayer = playerPosition - komaTransforms_[i].translate;
		toPlayer.y = 0.0f;
		if (Vector3Math::Dot(toPlayer, sideDirection) < 0.0f) {
			sideDirection = -sideDirection;
		}

		direction = sideDirection;
		return true;
	}

	return false;
}

void Boss::HitBossWithReflectedKoma(size_t index) {
	const size_t lowestIndex = GetLowestRemainingKomaIndex();
	if (lowestIndex < activeKomaCount_) {
		Vector3 incomingDirection = komaVelocities_[index];
		incomingDirection.y = 0.0f;
		incomingDirection = Vector3Math::NormalizeWithFallback(incomingDirection, { 0.0f, 0.0f, 1.0f });

		const float splitAngle = kKomaCollisionSplitAngle * std::numbers::pi_v<float> / 180.0f;
		const Vector3 hitKomaDirection = QuaternionMath::RotateVector(
			QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, splitAngle), incomingDirection);
		const Vector3 reflectedKomaDirection = QuaternionMath::RotateVector(
			QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, -splitAngle), incomingDirection);

		// 落下途中でも最下段まで落ちた前提にそろえてから吹き飛ばす。
		komaTransforms_[lowestIndex].translate.y = worldTransform_.translate.y + kKomaHalfHeight;
		komaColliders_[lowestIndex].SetOffset(komaTransforms_[lowestIndex].translate - worldTransform_.translate);

		// 衝突した2枚を進行方向から左右へ分け、ぶつかった手応えを見せる。
		LaunchKoma(lowestIndex, hitKomaDirection);
		komaVelocities_[index] = reflectedKomaDirection * kKomaLaunchSpeed;
		komaHitEffectPosition_ = komaTransforms_[index].translate;
		komaHitEffectDirection_ = -incomingDirection;
		isKomaHitEffect_ = true;
		SoundPlay(*hitKomaSe_, kHitKomaSeVolume, false);
	}

	// 打ち返した側も消さず、そのまま反対側へ弾けさせる。
	komaColliders_[index].SetEnabled(false);
	komaColliders_[index].SetLayer(CollisionLayer_BossBody);
	komaColliders_[index].SetMask(CollisionLayer_PlayerAttack);
	shotKomaIndex_ = kMaxKomaCount;
	isShotKomaReflected_ = false;
}

size_t Boss::GetStackedKomaCount() const {
	size_t count = 0;
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		if (komaStates_[i] == KomaState::kStacked) {
			++count;
		}

	}

	return count;
}

void Boss::StopFistAttack() {
	behaviorTree_.ForceAbort();
	debugRunningAction_ = -1;
	forcedRunningAction_ = -1;
	currentBattleAction_ = -1;
	fistAttackPhase_ = FistAttackPhase::kInactive;
	rocketPunchPhase_ = RocketPunchPhase::kInactive;
	scriptedAttackType_ = ScriptedAttackType::kNone;
	comboCount_ = 0;
	CancelKomaShotPreparation();
	isRocketPunchTelegraphVisible_ = false;
	isOrbitTelegraphVisible_ = false;
	for (size_t i = 0; i < kHandCount; ++i) {
		hands_.GetHand(i).attackCollider.SetEnabled(false);
	}

	isFistTargetMarkerVisible_ = false;
}

void Boss::UpdateDebugAction() {
	if (debugRunningAction_ < 0) {
		debugRunningAction_ = debugQueuedAction_;
		debugQueuedAction_ = -1;
		behaviorTree_.ForceAbort();
	}

	const NodeState result = UpdateActionByIndex(debugRunningAction_);
	if (result != NodeState::Running) {
		debugRunningAction_ = -1;
	}

}

void Boss::UpdateForcedAction() {
	if (forcedRunningAction_ < 0) {
		forcedRunningAction_ = forcedQueuedAction_;
		forcedQueuedAction_ = -1;
		behaviorTree_.ForceAbort();
	}

	const NodeState result = TrackActionResult(forcedRunningAction_, UpdateActionByIndex(forcedRunningAction_));
	if (result != NodeState::Running) {
		forcedRunningAction_ = -1;
	}

}

NodeState Boss::UpdateBehaviorAction(int32_t actionIndex) {
	const bool isContinuingAction = currentBattleAction_ == actionIndex;
	const bool reachedConsecutiveLimit = lastCompletedAction_ == actionIndex && consecutiveSameActionCount_ >= kMaxConsecutiveSameActionCount;
	if (!isContinuingAction && reachedConsecutiveLimit) {
		return NodeState::Failure;
	}

	return TrackActionResult(actionIndex, UpdateActionByIndex(actionIndex));
}

NodeState Boss::UpdateActionByIndex(int32_t actionIndex) {
	switch (actionIndex) {
	case 0:
		return UpdateFistAttack();
	case 1:
		return UpdateRocketPunch();
	case 2:
		return UpdateAlternatingSlam();
	case 3:
		return UpdateDoubleRocketPunch();
	case 4:
		return UpdatePincerAttack();
	case 5:
		return UpdateTripleShockWave();
	case 6:
		return UpdateOrbitHandsAttack();
	case 7:
		return UpdateKomaShotAttack();
	default:
		return NodeState::Failure;
	}

}

NodeState Boss::TrackActionResult(int32_t actionIndex, NodeState result) {
	if (result == NodeState::Running) {
		currentBattleAction_ = actionIndex;
	} else if (result == NodeState::Success && currentBattleAction_ == actionIndex) {
		currentBattleAction_ = -1;
		OnBattleActionFinished(actionIndex);
	} else if (result == NodeState::Failure && currentBattleAction_ == actionIndex) {
		currentBattleAction_ = -1;
	}

	return result;
}

void Boss::OnBattleActionFinished(int32_t actionIndex) {
	if (lastCompletedAction_ == actionIndex) {
		++consecutiveSameActionCount_;
	} else {
		lastCompletedAction_ = actionIndex;
		consecutiveSameActionCount_ = 1;
	}

	if (actionIndex == kKomaShotActionIndex) {
		actionsSinceKomaShot_ = 0;
		return;
	}

	if (phaseIndex_ < 2) {
		return;
	}

	++actionsSinceKomaShot_;
	if (actionsSinceKomaShot_ >= kActionsBeforeForcedKomaShot && GetStackedKomaCount() >= 3) {
		forcedQueuedAction_ = kKomaShotActionIndex;
	}

}

void Boss::UpdateFistColliders() {
	hands_.UpdateColliders(worldTransform_.translate, kFistRadius);
}

void Boss::UpdateHandFormation() {
	if (scriptedAttackType_ != ScriptedAttackType::kNone) {
		UpdateFistColliders();
		return;
	}

	const bool isAttackRunning = fistAttackPhase_ != FistAttackPhase::kInactive || rocketPunchPhase_ != RocketPunchPhase::kInactive;
	hands_.UpdateFormation(displayTransform_, headTransform_, kHandMinimumHomeHeight, kHandHeadHeightOffsetAtThreeKoma, kHandFollowSpeed, kHandRotationSpeed, kHandIdleYawOffset, kFistRadius, GetDeltaTime(), isAttackRunning, attackingHandIndex_);
}

void Boss::StartHandsEntrance() {
	isBattleStartWaiting_ = false;
	hands_.StartEntrance(displayTransform_, headTransform_, kHandMinimumHomeHeight, kHandHeadHeightOffsetAtThreeKoma, kHandEntranceDistance, kHandEntranceHeight);
}

void Boss::UpdateHandsEntrance() {
	const bool finished = hands_.UpdateEntrance(displayTransform_, headTransform_, kHandMinimumHomeHeight, kHandHeadHeightOffsetAtThreeKoma, kHandEntranceTime, kHandRotationSpeed, kHandIdleYawOffset, GetDeltaTime());
	if (finished) {
		if (!isInitialBattleSequenceActive_) {
			isBattleStartWaiting_ = true;
		}

		UpdateFistColliders();
	}

}

void Boss::StartHandReturn() {
	hands_.StartReturn();
}

void Boss::StartHandReturn(size_t handIndex) {
	hands_.StartReturn(handIndex);
}

void Boss::UpdateHandReturn() {
	const float returnSpeed = kHandReturnSpeed * (phaseIndex_ >= 2 ? kPhase3HandReturnSpeedMultiplier : 1.0f);
	hands_.UpdateReturn(displayTransform_, headTransform_, kHandMinimumHomeHeight, kHandHeadHeightOffsetAtThreeKoma, returnSpeed, kHandRotationSpeed, kHandIdleYawOffset, kFistRadius, GetDeltaTime());
}

Vector3 Boss::GetHandHomePosition(size_t handIndex) const {
	return hands_.GetHomePosition(handIndex, displayTransform_, headTransform_, kHandMinimumHomeHeight, kHandHeadHeightOffsetAtThreeKoma);
}

Quaternion Boss::GetHandIdleRotation(size_t handIndex) const {
	return hands_.GetIdleRotation(handIndex, displayTransform_, kHandIdleYawOffset);
}

Quaternion Boss::GetHandFacingRotation(const Vector3& direction) const {
	return hands_.GetFacingRotation(direction, displayTransform_);
}

void Boss::SmoothHandRotation(Transform& transform, const Quaternion& targetRotation) const {
	hands_.SmoothRotation(transform, targetRotation, kHandRotationSpeed, GetDeltaTime());
}

Vector3 Boss::GetRocketPunchChargePosition() const {
	const Vector3 homePosition = GetHandHomePosition(attackingHandIndex_);
	Vector3 outward = homePosition - displayTransform_.translate;
	outward.y = 0.0f;
	outward = Vector3Math::NormalizeWithFallback(outward, { 0.0f, 0.0f, 1.0f });

	// 普段の手の左右位置を保ちつつ、地面近くへ下ろして少しだけ外側へ構える。
	Vector3 chargePosition = homePosition + outward * kRocketPunchBossOffset;
	chargePosition.y = kFistRadius;
	return chargePosition;
}

void Boss::StartHandsFall() {
	hands_.StartFall();
	UpdateFistColliders();
}

void Boss::UpdateHandsFall() {
	hands_.UpdateFall(kHandFallGravity, kFistRadius, GetDeltaTime());
	UpdateFistColliders();
}

void Boss::DrawFistTargetMarker() {
	if (!isFistTargetMarkerVisible_ && !isOrbitTelegraphVisible_) {
		return;
	}

	Transform markerTransform = Transform::Identity();
	const float markerScale = isOrbitTelegraphVisible_ ? kOrbitTelegraphRadius * 2.0f : kFistTargetMarkerScale;
	markerTransform.scale = { markerScale, markerScale, markerScale };
	markerTransform.rotation = QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, 0.5f * std::numbers::pi_v<float>);
	markerTransform.translate = isOrbitTelegraphVisible_ ? displayTransform_.translate : fistTargetMarkerPosition_;
	markerTransform.translate.y = 0.03f;
	fistTargetMarkerSprite_.material_.color = { kFistTargetMarkerColor.x, kFistTargetMarkerColor.y, kFistTargetMarkerColor.z, kFistTargetMarkerAlpha };
	DrawSprite(fistTargetMarkerSprite_, MakeAffineMatrix(markerTransform.scale, markerTransform.rotation, markerTransform.translate), RenderDimension::Render3D);
}

void Boss::DrawRocketPunchTelegraph() {
	if (!isRocketPunchTelegraphVisible_) {
		return;
	}

	Vector3 drawDirection = rocketPunchDirection_;
	Vector3 drawPosition = rocketPunchTelegraphPosition_;
	if (isKomaShotPreparing_) {
		const float duration = (std::max)(kKomaShotPrepareTime, 0.01f);
		const float trackingEndTime = duration * std::clamp(kKomaShotTrackingRatio, 0.0f, 1.0f);
		const bool isTracking = komaShotPrepareTimer_ < trackingEndTime && playerTransform_;
		const Vector3 targetPosition = isTracking ? playerTransform_->translate : komaShotTarget_;
		// 追尾中は現在のプレイヤー座標を直接使い、点滅開始後だけ固定済み座標へ切り替える。
		Vector3 toTarget = targetPosition - worldTransform_.translate;
		toTarget.y = 0.0f;
		drawDirection = Vector3Math::NormalizeWithFallback(toTarget, komaShotDirection_);
		drawPosition = worldTransform_.translate + drawDirection * (attackTelegraphLength_ * 0.5f);
		drawPosition.y = kRocketPunchTelegraphGroundHeight;
	}

	// 射程の両端より少し大きなQuadを置き、シェーダーで一定幅の縁とフェードを描く。
	constexpr float kBorderAndFade = 0.36f;
	const float blinkAlpha = isKomaShotPreparing_ ? GetKomaShotBlinkAlpha() : 1.0f;
	rocketPunchTelegraphSprite_.material_.color = {
		kRocketPunchTelegraphColor.x,
		kRocketPunchTelegraphColor.y,
		kRocketPunchTelegraphColor.z,
		std::clamp(kRocketPunchTelegraphAlpha * blinkAlpha, 0.0f, 1.0f),
	};
	Transform telegraphTransform = Transform::Identity();
	telegraphTransform.scale = {
		(isKomaShotPreparing_ ? kKomaShotTelegraphWidth : kRocketPunchTelegraphWidth) + kBorderAndFade * 2.0f,
		attackTelegraphLength_ + kBorderAndFade * 2.0f,
		1.0f,
	};
	const float yaw = std::atan2(drawDirection.x, drawDirection.z);
	const Quaternion groundRotation = QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, 0.5f * std::numbers::pi_v<float>);
	telegraphTransform.rotation = QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, yaw) * groundRotation;
	telegraphTransform.translate = drawPosition;
	DrawSprite(rocketPunchTelegraphSprite_, MakeAffineMatrix(telegraphTransform.scale, telegraphTransform.rotation, telegraphTransform.translate), RenderDimension::Render3D);
}

float Boss::GetKomaShotBlinkAlpha() const {
	if (!isKomaShotPreparing_) {
		return 1.0f;
	}

	const float duration = (std::max)(kKomaShotPrepareTime, 0.01f);
	const float progress = std::clamp(komaShotPrepareTimer_ / duration, 0.0f, 1.0f);
	const float trackingRatio = std::clamp(kKomaShotTrackingRatio, 0.0f, 1.0f);
	if (progress < trackingRatio) {
		return 1.0f;
	}

	const float blinkDurationRatio = (std::max)(1.0f - trackingRatio, 0.001f);
	const float blinkProgress = std::clamp((progress - trackingRatio) / blinkDurationRatio, 0.0f, 1.0f);
	// 前半はゆっくり、発射直前ほど速く点滅し、最後だけ完全に表示して射出の瞬間を伝える。
	if (blinkProgress >= 0.92f) {
		return 1.0f;
	}

	const float blinkSpeed = kKomaShotBlinkStartSpeed + (kKomaShotBlinkEndSpeed - kKomaShotBlinkStartSpeed) * blinkProgress;
	const float blinkElapsedTime = (std::max)(komaShotPrepareTimer_ - duration * trackingRatio, 0.0f);
	const float pulse = std::cos(blinkElapsedTime * blinkSpeed * 2.0f * std::numbers::pi_v<float>) * 0.5f + 0.5f;
	return 0.18f + pulse * 0.82f;
}
