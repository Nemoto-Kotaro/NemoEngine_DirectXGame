#include "Boss.h"
#include "Game/Object/ShockWave/ShockWave.h"
#include "Engine/Utility/Easing/Easing.h"
#include <algorithm>
#include <cmath>
#include <numbers>

using namespace NemoEngine;

void Boss::Initialize(const std::map<std::string, Model*>& models) {
	models_[kKomaModelName] = models.at(kKomaModelName);
	models_[kKomaHeadModelName] = models.at(kKomaHeadModelName);
	models_[kLeftHandModelName] = models.at(kLeftHandModelName);
	models_[kRightHandModelName] = models.at(kRightHandModelName);
	// プレイヤーの正面に置く。後でボス出現演出の開始位置にも使う。
	worldTransform_.translate = { 0.0f, 0.0f, 8.0f };
	displayTransform_ = worldTransform_;
	SetStackTransforms();

	for (size_t i = 0; i < kMaxKomaCount; ++i) {
		komaColliders_[i].SetOwner(this);
		komaColliders_[i].SetShape(std::make_unique<CylinderShape>(kKomaRadius, kKomaHalfHeight));
		komaColliders_[i].SetOffset(komaTransforms_[i].translate - worldTransform_.translate);
		komaColliders_[i].SetLayer(CollisionLayer_BossBody);
		komaColliders_[i].SetMask(CollisionLayer_PlayerAttack);
	}

	headCollider_.SetOwner(this);
	headCollider_.SetShape(std::make_unique<CylinderShape>(2.0f, kHeadHalfHeight));
	headCollider_.SetOffset(headTransform_.translate - worldTransform_.translate + Vector3{ 0.0f, kHeadCenterFromOrigin, 0.0f });
	headCollider_.SetLayer(CollisionLayer_BossBody);
	headCollider_.SetMask(CollisionLayer_PlayerAttack);

	blockingCollider_.SetOwner(this);
	blockingCollider_.SetLayer(CollisionLayer_BossBody);
	blockingCollider_.SetMask(CollisionLayer_Player | CollisionLayer_BossHand);

	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		hand.transform = Transform::Identity();
		hand.transform.scale = { kFistRadius, kFistRadius, kFistRadius };
		hand.homePosition = GetHandHomePosition(i);
		hand.transform.translate = hand.homePosition;
		hand.collider.SetOwner(this);
		hand.collider.SetShape(std::make_unique<SphereShape>(kFistRadius));
		hand.collider.SetLayer(CollisionLayer_BossAttack);
		hand.collider.SetMask(CollisionLayer_PlayerHit);
		hand.collider.SetEnabled(false);
		hand.bodyCollider.SetOwner(this);
		hand.bodyCollider.SetShape(std::make_unique<SphereShape>(kFistRadius));
		hand.bodyCollider.SetLayer(CollisionLayer_BossHand);
		hand.bodyCollider.SetMask(CollisionLayer_Player | CollisionLayer_BossBody);
		hand.bodyCollider.SetEnabled(false);
	}

	fistTargetMarkerSprite_.texture_ = TextureLoad("resources/Textures/Lockon.png");
	fistTargetMarkerSprite_.material_.psoName = "Transparent";
	fistTargetMarkerSprite_.material_.color = { 1.0f, 0.2f, 0.2f, 0.85f };
	rocketPunchTelegraphSprite_.texture_ = GetWhiteTexture1x1();
	rocketPunchTelegraphSprite_.material_.psoName = "RocketPunchTelegraph";
	rocketPunchTelegraphSprite_.material_.color = { kRocketPunchTelegraphColor.x, kRocketPunchTelegraphColor.y, kRocketPunchTelegraphColor.z, kRocketPunchTelegraphAlpha };
	rocketPunchTelegraphSprite_.material_.enableLighting = false;
	// BTは攻撃単位を選択し、攻撃中の各フェーズはBoss側で継続して更新する。
	behaviorTree_.RegisterAction("BallSlam", [this]() { return UpdateFistAttack(); });
	behaviorTree_.RegisterAction("RocketPunch", [this]() { return UpdateRocketPunch(); });
	behaviorTree_.RegisterAction("AlternatingSlam", [this]() { return UpdateAlternatingSlam(); });
	behaviorTree_.RegisterAction("DoubleRocketPunch", [this]() { return UpdateDoubleRocketPunch(); });
	behaviorTree_.RegisterAction("Pincer", [this]() { return UpdatePincerAttack(); });
	behaviorTree_.RegisterAction("TripleShockWave", [this]() { return UpdateTripleShockWave(); });
	behaviorTree_.RegisterAction("OrbitHands", [this]() { return UpdateOrbitHandsAttack(); });
	behaviorTree_.RegisterAction("ChaseBlock", [this]() { return UpdateChaseBlockAttack(); });
	behaviorTree_.RegisterAction("KomaShot", [this]() { return UpdateKomaShotAttack(); });
	behaviorTree_.LoadBT(kBehaviorTreeFilePath);

	SetHeadOnlyTransform();
	ConfigureBlockingCollider();
	komaStates_.fill(KomaState::kHidden);
	for (Collider& collider : komaColliders_) {
		collider.SetLayer(CollisionLayer_BossBody);
		collider.SetMask(CollisionLayer_PlayerAttack);
		collider.SetEnabled(false);
	}

	shotKomaIndex_ = kMaxKomaCount;
	isShotKomaReflected_ = false;
	headCollider_.SetEnabled(true);
}

void Boss::Update() {
	ImGuiSetting();
	if (isGameOverBehaviorActive_) {
		// 攻撃は止めたまま現在の移動を続け、倒れたプレイヤーを見続ける。
		UpdateMovement();
		UpdateFacingPlayer();
		UpdateHandFormation();
		UpdateHandReturn();
		UpdateFistColliders();
		return;
	}

	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		hand.collider.SetSphereRadius(kFistRadius);
		hand.bodyCollider.SetSphereRadius(kFistRadius);
		// 討伐後に落ちた手も、攻撃ではなく障害物として残す。
		const bool isFinalHandFall = hand.isFalling || hand.isFallen;
		const bool isAttackingHand = scriptedAttackType_ != ScriptedAttackType::kNone || (i == attackingHandIndex_ && (fistAttackPhase_ != FistAttackPhase::kInactive || rocketPunchPhase_ != RocketPunchPhase::kInactive));
		hand.bodyCollider.SetEnabled(isActive_ && areHandsVisible_ && !hand.isEntering && !isAttackingHand && (finalDefeatPhase_ == FinalDefeatPhase::kNone || isFinalHandFall));
	}

	UpdateHandFormation();
	UpdateHandReturn();
	UpdateHandsEntrance();
	UpdateHandsFall();
	UpdateKomaSpawn();
	UpdateKomaStates();
	UpdateHeadHitReaction();
	if (finalDefeatPhase_ != FinalDefeatPhase::kNone) {
		UpdateFinalDefeat();
		return;
	}

	if (isActive_) {
		UpdateFacingPlayer();
	}

	if (isActive_ && !IsBattleIntroActive() && headHitReactionPhase_ == HeadHitReactionPhase::kInactive && spawnPhase_ == SpawnPhase::kComplete) {
		UpdateMovement();
		const bool isAttackRunning = fistAttackPhase_ != FistAttackPhase::kInactive || rocketPunchPhase_ != RocketPunchPhase::kInactive || scriptedAttackType_ != ScriptedAttackType::kNone || comboCount_ > 0;
		if (!isAttackRunning && attackIntervalTimer_ > 0.0f) {
			attackIntervalTimer_ = (std::max)(0.0f, attackIntervalTimer_ - GetDeltaTime());
		} else {
			behaviorTree_.Tick();
		}

	} else {
		StopFistAttack();
	}

}

void Boss::OnCollision(const CollisionInfo& collisionInfo) {
	if (shotKomaIndex_ < activeKomaCount_ && collisionInfo.self == &komaColliders_[shotKomaIndex_]) {
		if (collisionInfo.other->GetLayer() == CollisionLayer_BossBody && isShotKomaReflected_) {
			HitBossWithReflectedKoma(shotKomaIndex_);
			return;
		}

		if (collisionInfo.other->GetLayer() == CollisionLayer_PlayerHit && !isShotKomaReflected_) {
			komaColliders_[shotKomaIndex_].SetEnabled(false);
			return;
		}

	}

	if (collisionInfo.other != &blockingCollider_) {
		return;
	}

	for (Hand& hand : hands_) {
		if (collisionInfo.self == &hand.bodyCollider) {
			hand.transform.translate += collisionInfo.normal * (collisionInfo.penetration + 0.001f);
			UpdateFistColliders();
			return;
		}

	}

}

void Boss::UpdateFacingPlayer() {
	if (!playerTransform_) {
		return;
	}

	Vector3 toPlayer = playerTransform_->translate - worldTransform_.translate;
	toPlayer.y = 0.0f;
	if (Vector3Math::LengthSq(toPlayer) <= 0.0001f) {
		return;
	}

	// ボスOBJの正面は -Z 向きなので、プレイヤー方向へは180度反転して合わせる。
	const float targetYaw = std::atan2(toPlayer.x, toPlayer.z) + std::numbers::pi_v<float>;
	const Quaternion targetRotation = QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, targetYaw);
	const float rotationT = 1.0f - std::exp(-kFacingFollowSpeed * GetDeltaTime());
	displayTransform_.rotation = QuaternionMath::Slerp(displayTransform_.rotation, targetRotation, rotationT);
}

// ============================================================
// 通常移動
// ============================================================

void Boss::UpdateMovement() {
	if (!playerTransform_ || arenaRadius_ <= 0.0f || isHeadFalling_) {
		return;
	}

	for (size_t i = 0; i < activeKomaCount_; ++i) {
		// 場外へ飛んだ下段は本体の移動を止めない。落下中だけは段差の演出を優先する。
		if (komaStates_[i] == KomaState::kFalling) {
			return;
		}

	}

	const size_t phaseIndex = (std::min)(static_cast<size_t>(phaseIndex_), phaseMovementTypes_.size() - 1);
	const MovementType phaseMovementType = phaseMovementTypes_[phaseIndex];
	if (movementType_ != phaseMovementType) {
		movementType_ = phaseMovementType;
		ResetMovementState();
	}

	switch (movementType_) {
	case MovementType::kBounce:
		UpdateBounceMovement();
		break;
	case MovementType::kCircle:
		UpdateCircleMovement();
		break;
	case MovementType::kKeepDistance:
		UpdateKeepDistanceMovement();
		break;
	case MovementType::kOrbitPlayer:
		UpdatePlayerOrbitMovement();
		break;
	}

}

void Boss::StartGameOverBehavior() {
	if (isGameOverBehaviorActive_) {
		return;
	}

	//=============ゲームオーバー時の戦闘終了=============
	isGameOverBehaviorActive_ = true;
	isHandsEntranceActive_ = false;
	isBattleStartWaiting_ = false;
	isInitialBattleSequenceActive_ = false;
	isShockWaveRequested_ = false;
	StopFistAttack();
	for (Hand& hand : hands_) {
		hand.isEntering = false;
		hand.collider.SetEnabled(false);
		hand.bodyCollider.SetEnabled(false);
	}

	StartHandReturn();
}

void Boss::UpdateBounceMovement() {
	const float deltaTime = GetDeltaTime();
	Vector3 nextPosition = worldTransform_.translate + bounceVelocity_ * deltaTime;
	Vector3 offset = nextPosition - arenaCenter_;
	offset.y = 0.0f;
	const float moveRadius = GetMovementBoundaryRadius();
	const float offsetLength = Vector3Math::Length(offset);
	if (offsetLength > moveRadius && offsetLength > 0.0001f) {
		const Vector3 normal = offset / offsetLength;
		bounceVelocity_ = Vector3Math::Reflect(bounceVelocity_, normal);
		nextPosition = arenaCenter_ + normal * moveRadius;
		nextPosition.y = worldTransform_.translate.y;
	}

	MoveBoss(nextPosition - worldTransform_.translate);
}

void Boss::UpdateCircleMovement() {
	circleAngle_ += kCircleAngularSpeed * GetDeltaTime();
	const float moveRadius = (std::max)(0.0f, (std::min)(kCircleMoveRadius, arenaRadius_ - kKomaRadius));
	Vector3 targetPosition = kCircleCenter + Vector3{ std::cos(circleAngle_) * moveRadius, 0.0f, std::sin(circleAngle_) * moveRadius };
	targetPosition.y = worldTransform_.translate.y;

	Vector3 toTarget = targetPosition - worldTransform_.translate;
	toTarget.y = 0.0f;
	const float distance = Vector3Math::Length(toTarget);
	const float moveDistance = kMoveSpeed * GetDeltaTime();
	if (distance > 0.0001f) {
		MoveBoss(toTarget * (std::min)(1.0f, moveDistance / distance));
	}

}

void Boss::UpdateKeepDistanceMovement() {
	if (keepDistancePhase_ == KeepDistancePhase::kWait) {
		keepDistanceTimer_ += GetDeltaTime();
		if (keepDistanceTimer_ < kKeepDistanceWaitTime) {
			return;
		}

		keepDistancePhase_ = KeepDistancePhase::kMove;

		Vector3 direction = worldTransform_.translate - playerTransform_->translate;
		direction.y = 0.0f;
		direction = Vector3Math::NormalizeWithFallback(direction, { 0.0f, 0.0f, 1.0f });

		keepDistanceTarget_ = playerTransform_->translate + direction * kKeepDistance;
		Vector3 targetOffset = keepDistanceTarget_ - arenaCenter_;
		targetOffset.y = 0.0f;
		const float moveRadius = GetMovementBoundaryRadius();
		if (Vector3Math::Length(targetOffset) > moveRadius && moveRadius > 0.0f) {
			keepDistanceTarget_ = arenaCenter_ + Vector3Math::Normalize(targetOffset) * moveRadius;
		}

		keepDistanceTarget_.y = worldTransform_.translate.y;
	}

	Vector3 toTarget = keepDistanceTarget_ - worldTransform_.translate;
	toTarget.y = 0.0f;
	const float distance = Vector3Math::Length(toTarget);
	const float moveDistance = kMoveSpeed * GetDeltaTime();
	if (distance > moveDistance && distance > 0.0001f) {
		MoveBoss(toTarget * (moveDistance / distance));
		return;
	}

	if (distance > 0.0001f) {
		MoveBoss(toTarget);
	}

	keepDistancePhase_ = KeepDistancePhase::kWait;
	keepDistanceTimer_ = 0.0f;
}

void Boss::UpdatePlayerOrbitMovement() {
	// プレイヤーとの距離を保ちながら周囲を回り、移動の読み合いを増やす。
	circleAngle_ += kPlayerOrbitAngularSpeed * GetDeltaTime();
	Vector3 targetPosition = playerTransform_->translate + Vector3{
		std::cos(circleAngle_) * kPlayerOrbitDistance,
		0.0f,
		std::sin(circleAngle_) * kPlayerOrbitDistance,
	};

	Vector3 arenaOffset = targetPosition - arenaCenter_;
	arenaOffset.y = 0.0f;
	const float moveRadius = (std::max)(0.0f, arenaRadius_ - kKomaRadius);
	const float arenaDistance = Vector3Math::Length(arenaOffset);
	if (arenaDistance > moveRadius && arenaDistance > 0.0001f) {
		targetPosition = arenaCenter_ + arenaOffset * (moveRadius / arenaDistance);
	}

	targetPosition.y = worldTransform_.translate.y;
	Vector3 toTarget = targetPosition - worldTransform_.translate;
	toTarget.y = 0.0f;
	const float distance = Vector3Math::Length(toTarget);
	const float moveDistance = kMoveSpeed * GetDeltaTime();
	if (distance > 0.0001f) {
		MoveBoss(toTarget * (std::min)(1.0f, moveDistance / distance));
	}

}

void Boss::MoveBoss(const Vector3& delta) {
	worldTransform_.translate += delta;
	displayTransform_.translate += delta;
	for (size_t i = 0; i < kMaxKomaCount; ++i) {
		// 射出済みのコマは独立したワールド座標で飛ぶため、ボス本体の移動を加算しない。
		if (komaStates_[i] != KomaState::kLaunched) {
			komaTransforms_[i].translate += delta;
		}

	}

	headTransform_.translate += delta;
	// 拳は本体移動に追従させない。Colliderだけ現在のワールド座標へ更新する。
	UpdateFistColliders();
}

void Boss::ResetMovementState() {
	Vector3 offset = worldTransform_.translate - arenaCenter_;
	offset.y = 0.0f;
	if (Vector3Math::LengthSq(offset) > 0.0001f) {
		circleAngle_ = std::atan2(offset.z, offset.x);
	}

	keepDistancePhase_ = KeepDistancePhase::kMove;
	keepDistanceTimer_ = 0.0f;
	if (playerTransform_) {
		Vector3 direction = worldTransform_.translate - playerTransform_->translate;
		direction.y = 0.0f;
		direction = Vector3Math::NormalizeWithFallback(direction, { 0.0f, 0.0f, 1.0f });

		keepDistanceTarget_ = playerTransform_->translate + direction * kKeepDistance;
		keepDistanceTarget_.y = worldTransform_.translate.y;
	}

}

float Boss::GetMovementBoundaryRadius() const {
	return (std::max)(0.0f, (std::min)(kBounceMoveRadius, arenaRadius_ - kKomaRadius));
}

void Boss::DrawMovementBoundary() const {
#ifdef _DEBUG
	if (!isMovementBoundaryVisible_ || (movementType_ != MovementType::kBounce && movementType_ != MovementType::kKeepDistance)) {
		return;
	}

	constexpr uint32_t kSegmentCount = 32;
	constexpr float kDrawHeight = 0.05f;
	constexpr Vector4 kColor = { 1.0f, 0.55f, 0.12f, 1.0f };
	const float radius = GetMovementBoundaryRadius();
	for (uint32_t i = 0; i < kSegmentCount; ++i) {
		const float beginAngle = (2.0f * std::numbers::pi_v<float> * static_cast<float>(i)) / kSegmentCount;
		const float endAngle = (2.0f * std::numbers::pi_v<float> * static_cast<float>(i + 1)) / kSegmentCount;
		const Vector3 begin = arenaCenter_ + Vector3{ std::cos(beginAngle) * radius, kDrawHeight, std::sin(beginAngle) * radius };
		const Vector3 end = arenaCenter_ + Vector3{ std::cos(endAngle) * radius, kDrawHeight, std::sin(endAngle) * radius };
		DrawLine(begin, end, kColor);
	}

#endif
}

// ============================================================
// 調整値の登録と適用
// ============================================================

void Boss::RegisterGlobalVariables() {
	GetGlobalVariables()->CreatGroup(className);
	GetGlobalVariables()->AddItem(className, "kKomaLaunchSpeed", kKomaLaunchSpeed);
	GetGlobalVariables()->AddItem(className, "kKomaSupportReleaseDistance", kKomaSupportReleaseDistance);
	GetGlobalVariables()->AddItem(className, "kMoveSpeed", kMoveSpeed);
	GetGlobalVariables()->AddItem(className, "kAttackInterval", kAttackInterval);
	GetGlobalVariables()->AddItem(className, "kBounceMoveRadius", kBounceMoveRadius);
	GetGlobalVariables()->AddItem(className, "kCircleCenter", kCircleCenter);
	GetGlobalVariables()->AddItem(className, "kCircleMoveRadius", kCircleMoveRadius);
	GetGlobalVariables()->AddItem(className, "kCircleAngularSpeed", kCircleAngularSpeed);
	GetGlobalVariables()->AddItem(className, "kKeepDistance", kKeepDistance);
	GetGlobalVariables()->AddItem(className, "kKeepDistanceWaitTime", kKeepDistanceWaitTime);
	GetGlobalVariables()->AddItem(className, "kPlayerOrbitDistance", kPlayerOrbitDistance);
	GetGlobalVariables()->AddItem(className, "kPlayerOrbitAngularSpeed", kPlayerOrbitAngularSpeed);
	for (size_t i = 0; i < phaseMovementTypes_.size(); ++i) {
		GetGlobalVariables()->AddItem(className, "kPhaseMovementType" + std::to_string(i + 1), static_cast<int32_t>(phaseMovementTypes_[i]));
	}

	GetGlobalVariables()->AddItem(className, "kFistRadius", kFistRadius);
	GetGlobalVariables()->AddItem(className, "kFistRaiseHeight", kFistRaiseHeight);
	GetGlobalVariables()->AddItem(className, "kFistRaiseTime", kFistRaiseTime);
	GetGlobalVariables()->AddItem(className, "kFistLockOnTime", kFistLockOnTime);
	GetGlobalVariables()->AddItem(className, "kFistSlamTime", kFistSlamTime);
	GetGlobalVariables()->AddItem(className, "kFistImpactWaitTime", kFistImpactWaitTime);
	GetGlobalVariables()->AddItem(className, "kFistCooldownTime", kFistCooldownTime);
	GetGlobalVariables()->AddItem(className, "kFistShakeAmplitude", kFistShakeAmplitude);
	GetGlobalVariables()->AddItem(className, "kFistShakeFrequency", kFistShakeFrequency);
	GetGlobalVariables()->AddItem(className, "kHandReturnSpeed", kHandReturnSpeed);
	GetGlobalVariables()->AddItem(className, "kHandRotationSpeed", kHandRotationSpeed);
	GetGlobalVariables()->AddItem(className, "kHandIdleYawOffset", kHandIdleYawOffset);
	GetGlobalVariables()->AddItem(className, "kHandEntranceTime", kHandEntranceTime);
	GetGlobalVariables()->AddItem(className, "kHandEntranceDistance", kHandEntranceDistance);
	GetGlobalVariables()->AddItem(className, "kHandEntranceHeight", kHandEntranceHeight);
	GetGlobalVariables()->AddItem(className, "kRocketPunchTelegraphColor", kRocketPunchTelegraphColor);
	GetGlobalVariables()->AddItem(className, "kRocketPunchTelegraphAlpha", kRocketPunchTelegraphAlpha);
	GetGlobalVariables()->AddItem(className, "kPatternPrepareTime", kPatternPrepareTime);
	GetGlobalVariables()->AddItem(className, "kPatternAttackTime", kPatternAttackTime);
	GetGlobalVariables()->AddItem(className, "kPatternWaitTime", kPatternWaitTime);
	GetGlobalVariables()->AddItem(className, "kPincerDistance", kPincerDistance);
	GetGlobalVariables()->AddItem(className, "kOrbitHandRadius", kOrbitHandRadius);
	GetGlobalVariables()->AddItem(className, "kOrbitHandTime", kOrbitHandTime);
	GetGlobalVariables()->AddItem(className, "kChaseTime", kChaseTime);
	GetGlobalVariables()->AddItem(className, "kAlternatingSlamCount", kAlternatingSlamCount);
	GetGlobalVariables()->AddItem(className, "kDoubleRocketCount", kDoubleRocketCount);
	GetGlobalVariables()->AddItem(className, "kTripleShockWaveInterval", kTripleShockWaveInterval);
	GetGlobalVariables()->AddItem(className, "kKomaShotPrepareTime", kKomaShotPrepareTime);
	GetGlobalVariables()->AddItem(className, "kKomaShotSpeed", kKomaShotSpeed);
	GetGlobalVariables()->AddItem(className, "kKomaReflectSpeed", kKomaReflectSpeed);
	GetGlobalVariables()->AddItem(className, "kKomaReflectCorrectionAngle", kKomaReflectCorrectionAngle);
	GetGlobalVariables()->AddItem(className, "kKomaCollisionSplitAngle", kKomaCollisionSplitAngle);
	GetGlobalVariables()->AddItem(className, "kKomaShotTelegraphWidth", kKomaShotTelegraphWidth);
	GetGlobalVariables()->AddItem(className, "kKomaShotBlinkStartSpeed", kKomaShotBlinkStartSpeed);
	GetGlobalVariables()->AddItem(className, "kKomaShotBlinkEndSpeed", kKomaShotBlinkEndSpeed);
	GetGlobalVariables()->AddItem(className, "kFistTargetMarkerScale", kFistTargetMarkerScale);
	GetGlobalVariables()->AddItem(className, "kFistTargetMarkerColor", kFistTargetMarkerColor);
	GetGlobalVariables()->AddItem(className, "kFistTargetMarkerAlpha", kFistTargetMarkerAlpha);
	GetGlobalVariables()->AddItem(className, "kFistDamage", kFistDamage);
	GetGlobalVariables()->AddItem(className, "kHeadHitKnockbackTime", kHeadHitKnockbackTime);
	GetGlobalVariables()->AddItem(className, "kHeadHitStunTime", kHeadHitStunTime);
	GetGlobalVariables()->AddItem(className, "kHeadHitKnockbackDistance", kHeadHitKnockbackDistance);
	GetGlobalVariables()->AddItem(className, "kHeadHitTiltAngle", kHeadHitTiltAngle);
	GetGlobalVariables()->AddItem(className, "kHeadHitShakeAmplitude", kHeadHitShakeAmplitude);
	GetGlobalVariables()->AddItem(className, "kHeadHitShakeFrequency", kHeadHitShakeFrequency);
	GetGlobalVariables()->AddItem(className, "kHeadSlamTime", kHeadSlamTime);
	GetGlobalVariables()->AddItem(className, "kHeadSlamRecoveryTime", kHeadSlamRecoveryTime);
	GetGlobalVariables()->AddItem(className, "kHeadSlamHopHeight", kHeadSlamHopHeight);
	GetGlobalVariables()->AddItem(className, "kHeadSlamKnockbackRadius", kHeadSlamKnockbackRadius);
	GetGlobalVariables()->AddItem(className, "kHeadSlamKnockbackSpeed", kHeadSlamKnockbackSpeed);
	GetGlobalVariables()->AddItem(className, "kHeadSlamKnockbackAngle", kHeadSlamKnockbackAngle);
	GetGlobalVariables()->AddItem(className, "kIntroJumpSpinTime", kIntroJumpSpinTime);
	GetGlobalVariables()->AddItem(className, "kIntroJumpHeight", kIntroJumpHeight);
	GetGlobalVariables()->AddItem(className, "kIntroHandsStartTiming", kIntroHandsStartTiming);
	GetGlobalVariables()->AddItem(className, "kFinalStaggerTime", kFinalStaggerTime);
	GetGlobalVariables()->AddItem(className, "kFinalStaggerEdgeInset", kFinalStaggerEdgeInset);
	GetGlobalVariables()->AddItem(className, "kFinalBalanceHeightOffset", kFinalBalanceHeightOffset);
	GetGlobalVariables()->AddItem(className, "kFinalBalanceAmplitude", kFinalBalanceAmplitude);
	GetGlobalVariables()->AddItem(className, "kFinalBalanceFrequency", kFinalBalanceFrequency);
	GetGlobalVariables()->AddItem(className, "kFinalBalanceTiltAngle", kFinalBalanceTiltAngle);
	GetGlobalVariables()->AddItem(className, "kFinalLaunchTime", kFinalLaunchTime);
	GetGlobalVariables()->AddItem(className, "kFinalLaunchSpeed", kFinalLaunchSpeed);
	GetGlobalVariables()->AddItem(className, "kFinalStarCameraHoldTime", kFinalStarCameraHoldTime);
	GetGlobalVariables()->AddItem(className, "kFinalStarWaitTime", kFinalStarWaitTime);
	GetGlobalVariables()->AddItem(className, "kHandFallGravity", kHandFallGravity);
}

void Boss::ApplyGlobalVariables() {
	kKomaLaunchSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaLaunchSpeed");
	kKomaSupportReleaseDistance = GetGlobalVariables()->GetValue<float>(className, "kKomaSupportReleaseDistance");
	kMoveSpeed = GetGlobalVariables()->GetValue<float>(className, "kMoveSpeed");
	kAttackInterval = GetGlobalVariables()->GetValue<float>(className, "kAttackInterval");
	kBounceMoveRadius = GetGlobalVariables()->GetValue<float>(className, "kBounceMoveRadius");
	kCircleCenter = GetGlobalVariables()->GetValue<Vector3>(className, "kCircleCenter");
	kCircleMoveRadius = GetGlobalVariables()->GetValue<float>(className, "kCircleMoveRadius");
	kCircleAngularSpeed = GetGlobalVariables()->GetValue<float>(className, "kCircleAngularSpeed");
	kKeepDistance = GetGlobalVariables()->GetValue<float>(className, "kKeepDistance");
	kKeepDistanceWaitTime = GetGlobalVariables()->GetValue<float>(className, "kKeepDistanceWaitTime");
	kPlayerOrbitDistance = GetGlobalVariables()->GetValue<float>(className, "kPlayerOrbitDistance");
	kPlayerOrbitAngularSpeed = GetGlobalVariables()->GetValue<float>(className, "kPlayerOrbitAngularSpeed");
	for (size_t i = 0; i < phaseMovementTypes_.size(); ++i) {
		const int32_t movementType = GetGlobalVariables()->GetValue<int32_t>(className, "kPhaseMovementType" + std::to_string(i + 1));
		phaseMovementTypes_[i] = static_cast<MovementType>(std::clamp(movementType, 0, static_cast<int32_t>(MovementType::kOrbitPlayer)));
	}

	kFistRadius = GetGlobalVariables()->GetValue<float>(className, "kFistRadius");
	kFistRaiseHeight = GetGlobalVariables()->GetValue<float>(className, "kFistRaiseHeight");
	kFistRaiseTime = GetGlobalVariables()->GetValue<float>(className, "kFistRaiseTime");
	kFistLockOnTime = GetGlobalVariables()->GetValue<float>(className, "kFistLockOnTime");
	kFistSlamTime = GetGlobalVariables()->GetValue<float>(className, "kFistSlamTime");
	kFistImpactWaitTime = GetGlobalVariables()->GetValue<float>(className, "kFistImpactWaitTime");
	kFistCooldownTime = GetGlobalVariables()->GetValue<float>(className, "kFistCooldownTime");
	kFistShakeAmplitude = GetGlobalVariables()->GetValue<float>(className, "kFistShakeAmplitude");
	kFistShakeFrequency = GetGlobalVariables()->GetValue<float>(className, "kFistShakeFrequency");
	kHandReturnSpeed = GetGlobalVariables()->GetValue<float>(className, "kHandReturnSpeed");
	kHandRotationSpeed = GetGlobalVariables()->GetValue<float>(className, "kHandRotationSpeed");
	kHandIdleYawOffset = GetGlobalVariables()->GetValue<float>(className, "kHandIdleYawOffset");
	kHandEntranceTime = GetGlobalVariables()->GetValue<float>(className, "kHandEntranceTime");
	kHandEntranceDistance = GetGlobalVariables()->GetValue<float>(className, "kHandEntranceDistance");
	kHandEntranceHeight = GetGlobalVariables()->GetValue<float>(className, "kHandEntranceHeight");
	kRocketPunchTelegraphColor = GetGlobalVariables()->GetValue<Vector3>(className, "kRocketPunchTelegraphColor");
	kRocketPunchTelegraphAlpha = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchTelegraphAlpha");
	kPatternPrepareTime = GetGlobalVariables()->GetValue<float>(className, "kPatternPrepareTime");
	kPatternAttackTime = GetGlobalVariables()->GetValue<float>(className, "kPatternAttackTime");
	kPatternWaitTime = GetGlobalVariables()->GetValue<float>(className, "kPatternWaitTime");
	kPincerDistance = GetGlobalVariables()->GetValue<float>(className, "kPincerDistance");
	kOrbitHandRadius = GetGlobalVariables()->GetValue<float>(className, "kOrbitHandRadius");
	kOrbitHandTime = GetGlobalVariables()->GetValue<float>(className, "kOrbitHandTime");
	kChaseTime = GetGlobalVariables()->GetValue<float>(className, "kChaseTime");
	kAlternatingSlamCount = GetGlobalVariables()->GetValue<int32_t>(className, "kAlternatingSlamCount");
	kDoubleRocketCount = GetGlobalVariables()->GetValue<int32_t>(className, "kDoubleRocketCount");
	kTripleShockWaveInterval = GetGlobalVariables()->GetValue<float>(className, "kTripleShockWaveInterval");
	kKomaShotPrepareTime = GetGlobalVariables()->GetValue<float>(className, "kKomaShotPrepareTime");
	kKomaShotSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaShotSpeed");
	kKomaReflectSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaReflectSpeed");
	kKomaReflectCorrectionAngle = GetGlobalVariables()->GetValue<float>(className, "kKomaReflectCorrectionAngle");
	kKomaCollisionSplitAngle = GetGlobalVariables()->GetValue<float>(className, "kKomaCollisionSplitAngle");
	kKomaShotTelegraphWidth = GetGlobalVariables()->GetValue<float>(className, "kKomaShotTelegraphWidth");
	kKomaShotBlinkStartSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaShotBlinkStartSpeed");
	kKomaShotBlinkEndSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaShotBlinkEndSpeed");
	kFistTargetMarkerScale = GetGlobalVariables()->GetValue<float>(className, "kFistTargetMarkerScale");
	kFistTargetMarkerColor = GetGlobalVariables()->GetValue<Vector3>(className, "kFistTargetMarkerColor");
	kFistTargetMarkerAlpha = GetGlobalVariables()->GetValue<float>(className, "kFistTargetMarkerAlpha");
	kFistDamage = GetGlobalVariables()->GetValue<int32_t>(className, "kFistDamage");
	kHeadHitKnockbackTime = GetGlobalVariables()->GetValue<float>(className, "kHeadHitKnockbackTime");
	kHeadHitStunTime = GetGlobalVariables()->GetValue<float>(className, "kHeadHitStunTime");
	kHeadHitKnockbackDistance = GetGlobalVariables()->GetValue<float>(className, "kHeadHitKnockbackDistance");
	kHeadHitTiltAngle = GetGlobalVariables()->GetValue<float>(className, "kHeadHitTiltAngle");
	kHeadHitShakeAmplitude = GetGlobalVariables()->GetValue<float>(className, "kHeadHitShakeAmplitude");
	kHeadHitShakeFrequency = GetGlobalVariables()->GetValue<float>(className, "kHeadHitShakeFrequency");
	kHeadSlamTime = GetGlobalVariables()->GetValue<float>(className, "kHeadSlamTime");
	kHeadSlamRecoveryTime = GetGlobalVariables()->GetValue<float>(className, "kHeadSlamRecoveryTime");
	kHeadSlamHopHeight = GetGlobalVariables()->GetValue<float>(className, "kHeadSlamHopHeight");
	kHeadSlamKnockbackRadius = GetGlobalVariables()->GetValue<float>(className, "kHeadSlamKnockbackRadius");
	kHeadSlamKnockbackSpeed = GetGlobalVariables()->GetValue<float>(className, "kHeadSlamKnockbackSpeed");
	kHeadSlamKnockbackAngle = GetGlobalVariables()->GetValue<float>(className, "kHeadSlamKnockbackAngle");
	kIntroJumpSpinTime = GetGlobalVariables()->GetValue<float>(className, "kIntroJumpSpinTime");
	kIntroJumpHeight = GetGlobalVariables()->GetValue<float>(className, "kIntroJumpHeight");
	kIntroHandsStartTiming = GetGlobalVariables()->GetValue<float>(className, "kIntroHandsStartTiming");
	kFinalStaggerTime = GetGlobalVariables()->GetValue<float>(className, "kFinalStaggerTime");
	kFinalStaggerEdgeInset = GetGlobalVariables()->GetValue<float>(className, "kFinalStaggerEdgeInset");
	kFinalBalanceHeightOffset = GetGlobalVariables()->GetValue<float>(className, "kFinalBalanceHeightOffset");
	kFinalBalanceAmplitude = GetGlobalVariables()->GetValue<float>(className, "kFinalBalanceAmplitude");
	kFinalBalanceFrequency = GetGlobalVariables()->GetValue<float>(className, "kFinalBalanceFrequency");
	kFinalBalanceTiltAngle = GetGlobalVariables()->GetValue<float>(className, "kFinalBalanceTiltAngle");
	kFinalLaunchTime = GetGlobalVariables()->GetValue<float>(className, "kFinalLaunchTime");
	kFinalLaunchSpeed = GetGlobalVariables()->GetValue<float>(className, "kFinalLaunchSpeed");
	kFinalStarCameraHoldTime = GetGlobalVariables()->GetValue<float>(className, "kFinalStarCameraHoldTime");
	kFinalStarWaitTime = GetGlobalVariables()->GetValue<float>(className, "kFinalStarWaitTime");
	kHandFallGravity = GetGlobalVariables()->GetValue<float>(className, "kHandFallGravity");
}

void Boss::Draw() {
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		if (isKomaVisible_[i]) {
			if (isKomaShotPreparing_ && i == shotKomaIndex_ && GetKomaShotBlinkAlpha() < 0.50f) {
				continue;
			}

			// 飛行中はワールド座標で描画する。見た目用のボス回転を掛けると、飛ぶ軌道まで回転してしまう。
			const Transform drawTransform = komaStates_[i] == KomaState::kLaunched ? komaTransforms_[i] : MakeDisplayTransform(komaTransforms_[i]);
			DrawModel(*models_.at(kKomaModelName), drawTransform);
		}

	}

	if (!isDefeatHeadHidden_) {
		DrawModel(*models_.at(kKomaHeadModelName), MakeDisplayTransform(headTransform_));
	}

	if (isActive_ && areHandsVisible_) {
		for (size_t i = 0; i < kHandCount; ++i) {
			// モデルの正面基準に合わせ、local -X 側を右手、local +X 側を左手として表示する。
			const char* modelName = i == 0 ? kRightHandModelName : kLeftHandModelName;
			DrawModel(*models_.at(modelName), hands_[i].transform);
		}

	}

	DrawMovementBoundary();
	DrawFistTargetMarker();
	DrawRocketPunchTelegraph();
}

// ============================================================
// 出現演出
// ============================================================

void Boss::StartKomaSpawn() {
	if (isDefeated_) {
		return;
	}

	const bool canStartFromHeadOnly = spawnPhase_ == SpawnPhase::kHeadOnly;
	const bool canRestartAfterAllKoma = spawnPhase_ == SpawnPhase::kComplete && GetLowestStackedKomaIndex() == activeKomaCount_ && !isHeadFalling_;
	if (!canStartFromHeadOnly && !canRestartAfterAllKoma) {
		return;
	}

	// 現在の山をすべて処理した後で、ここから次フェーズの段数へ切り替える。
	activeKomaCount_ = nextKomaCount_;
	pendingStackFallLaunchIndex_ = kMaxKomaCount;
	komaStates_.fill(KomaState::kHidden);
	isKomaVisible_.fill(false);
	for (Collider& collider : komaColliders_) {
		collider.SetEnabled(false);
	}

	pendingStackFallLaunchIndex_ = kMaxKomaCount;
	SetHeadOnlyTransform();
	headCollider_.SetEnabled(true);
	ConfigureBlockingCollider();
	spawnedKomaCount_ = 0;
	spawnTimer_ = 0.0f;
	spawnPhase_ = SpawnPhase::kInterval;
}

void Boss::SetStackedState() {
	CancelKomaShotPreparation();
	SetStackTransforms();
	isKomaVisible_.fill(false);
	komaStates_.fill(KomaState::kHidden);
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		isKomaVisible_[i] = true;
		komaStates_[i] = KomaState::kStacked;
	}

	for (Collider& collider : komaColliders_) {
		collider.SetLayer(CollisionLayer_BossBody);
		collider.SetMask(CollisionLayer_PlayerAttack);
		collider.SetEnabled(false);
	}

	shotKomaIndex_ = kMaxKomaCount;
	isShotKomaReflected_ = false;
	EnableStackColliders(true);
	headCollider_.SetEnabled(true);
	ConfigureBlockingCollider();
	spawnPhase_ = SpawnPhase::kComplete;
	attackIntervalTimer_ = kAttackInterval;
	ResetMovementState();
}

bool Boss::ConsumeKomaSpawnImpact() {
	const bool impact = isKomaSpawnImpact_;
	isKomaSpawnImpact_ = false;
	return impact;
}

bool Boss::ConsumeHeadFallImpact() {
	const bool impact = isHeadFallImpact_;
	isHeadFallImpact_ = false;
	return impact;
}

bool Boss::ConsumeHeadSlamImpact(Vector3& position) {
	if (!isHeadSlamImpactRequested_) {
		return false;
	}

	position = headSlamImpactPosition_;
	isHeadSlamImpactRequested_ = false;
	return true;
}

bool Boss::ConsumeDefeatRequest() {
	const bool request = isDefeatRequested_;
	isDefeatRequested_ = false;
	return request;
}

bool Boss::ConsumeAttackHit() {
	const bool attackHit = isAttackHit_;
	isAttackHit_ = false;
	return attackHit;
}

bool Boss::ConsumeKomaHitEffect(Vector3& position, Vector3& direction) {
	if (!isKomaHitEffect_) {
		return false;
	}

	position = komaHitEffectPosition_;
	direction = komaHitEffectDirection_;
	isKomaHitEffect_ = false;
	return true;
}

bool Boss::ConsumeShockWaveRequest(Vector3& position) {
	if (!isShockWaveRequested_) {
		return false;
	}

	position = shockWaveRequestPosition_;
	isShockWaveRequested_ = false;
	return true;
}

bool Boss::ConsumeDefeatStarEffect(Vector3& position) {
	if (!isDefeatStarRequested_) {
		return false;
	}

	position = defeatStarPosition_;
	isDefeatStarRequested_ = false;
	return true;
}

bool Boss::HitKoma(const Collider* collider, const Vector3& direction, const Vector3& contactPoint) {
	if (spawnPhase_ != SpawnPhase::kComplete) {
		return false;
	}

	for (size_t i = 0; i < activeKomaCount_; ++i) {
		if (collider != &komaColliders_[i] || i != GetLowestStackedKomaIndex()) {
			continue;
		}

		Vector3 hitDirection = direction;
		hitDirection = Vector3Math::NormalizeWithFallback(hitDirection, { 0.0f, 0.0f, 1.0f });
		komaHitEffectPosition_ = contactPoint;
		komaHitEffectDirection_ = -hitDirection;
		isKomaHitEffect_ = true;
		isAttackHit_ = true;
		if (isKomaShotPreparing_ && shotKomaIndex_ == i) {
			CancelKomaShotPreparation();
		}

		LaunchKoma(i, direction);
		return true;
	}

	return false;
}

bool Boss::HitByAttack(const CollisionInfo& collisionInfo, const Vector3& direction) {
	if (shotKomaIndex_ < activeKomaCount_ && collisionInfo.other == &komaColliders_[shotKomaIndex_] && komaStates_[shotKomaIndex_] == KomaState::kLaunched) {
		ReflectShotKoma(shotKomaIndex_, direction);
		return true;
	}

	if (collisionInfo.other == &headCollider_ && finalDefeatPhase_ == FinalDefeatPhase::kBalance) {
		StartFinalLaunch(direction);
		return true;
	}

	const bool canStartFromHeadOnly = spawnPhase_ == SpawnPhase::kHeadOnly;
	const bool canRestartAfterAllKoma = spawnPhase_ == SpawnPhase::kComplete && GetLowestStackedKomaIndex() == activeKomaCount_ && !isHeadFalling_;
	if (collisionInfo.other == &headCollider_ && !isDefeated_ && (canStartFromHeadOnly || canRestartAfterAllKoma)) {
		isAttackHit_ = true;
		if (!isAwakened_) {
			// 最初の一撃は起動用。HPは減らさず、3段の状態から戦闘を始める。
			isAwakened_ = true;
			isActive_ = true;
			isInitialBattleSequenceActive_ = true;
			hasIntroHandsStarted_ = false;
			ResetMovementState();
		} else {
			--health_;
			if (health_ <= 0) {
				StartFinalStagger(direction);
				return true;
			} else {
				++phaseIndex_;
				nextKomaCount_ = kPhaseKomaCounts[phaseIndex_];
			}

		}

		StartHeadHitReaction(direction);
		return true;
	}

	return HitKoma(collisionInfo.other, direction, collisionInfo.contactPoint);
}

void Boss::SetArenaBoundary(const Vector3& center, float radius) {
	arenaCenter_ = center;
	arenaRadius_ = radius;
}

void Boss::SetHeadOnlyTransform() {
	isKomaVisible_.fill(false);
	headTransform_ = Transform::Identity();
	headTransform_.translate = worldTransform_.translate;
	headTransform_.translate.y += kHeadBottomFromOrigin;
	headCollider_.SetOffset(headTransform_.translate - worldTransform_.translate + Vector3{ 0.0f, kHeadCenterFromOrigin, 0.0f });
}

// ============================================================
// 頭被弾リアクション
// ============================================================

void Boss::StartHeadHitReaction(const Vector3& direction) {
	StartHandReturn();
	headHitDirection_ = direction;
	headHitDirection_.y = 0.0f;
	headHitDirection_ = Vector3Math::NormalizeWithFallback(headHitDirection_, { 0.0f, 0.0f, 1.0f });
	headHitBaseTransform_ = headTransform_;
	headHitReactionTimer_ = 0.0f;
	headHitReactionPhase_ = HeadHitReactionPhase::kKnockback;
	// 硬直中に追加で殴られず、生成演出に入るまで頭を無敵にする。
	headCollider_.SetEnabled(false);
}

void Boss::UpdateHeadHitReaction() {
	if (headHitReactionPhase_ == HeadHitReactionPhase::kInactive) {
		return;
	}

	headHitReactionTimer_ += GetDeltaTime();
	const Vector3 tiltAxis = { -headHitDirection_.z, 0.0f, headHitDirection_.x };

	if (headHitReactionPhase_ == HeadHitReactionPhase::kKnockback) {
		const float t = std::clamp(headHitReactionTimer_ / (std::max)(kHeadHitKnockbackTime, 0.01f), 0.0f, 1.0f);
		const float easeOutT = Ease::OutQuad(t);
		headTransform_ = headHitBaseTransform_;
		headTransform_.translate += headHitDirection_ * (kHeadHitKnockbackDistance * easeOutT);
		headTransform_.rotation = QuaternionMath::AxisAngle(tiltAxis, -kHeadHitTiltAngle * easeOutT);
		if (t >= 1.0f) {
			headHitReactionPhase_ = HeadHitReactionPhase::kStun;
			headHitReactionTimer_ = 0.0f;
		}

		return;
	}

	if (headHitReactionPhase_ == HeadHitReactionPhase::kStun) {
		const float shakeAngle = headHitReactionTimer_ * kHeadHitShakeFrequency;
		const Vector3 side = { -headHitDirection_.z, 0.0f, headHitDirection_.x };
		headTransform_ = headHitBaseTransform_;
		headTransform_.translate += headHitDirection_ * kHeadHitKnockbackDistance;
		headTransform_.translate += side * (std::sin(shakeAngle) * kHeadHitShakeAmplitude);
		headTransform_.translate.y += std::cos(shakeAngle * 1.41f) * kHeadHitShakeAmplitude * 0.35f;
		headTransform_.rotation = QuaternionMath::AxisAngle(tiltAxis, -kHeadHitTiltAngle + std::sin(shakeAngle * 1.23f) * kHeadHitTiltAngle * 0.20f);

		if (headHitReactionTimer_ >= kHeadHitStunTime) {
			headSlamStartTransform_ = headTransform_;
			headHitReactionTimer_ = 0.0f;
			headHitReactionPhase_ = HeadHitReactionPhase::kSlam;
		}

		return;
	}

	if (headHitReactionPhase_ == HeadHitReactionPhase::kSlam) {
		const float t = std::clamp(headHitReactionTimer_ / (std::max)(kHeadSlamTime, 0.01f), 0.0f, 1.0f);
		headTransform_ = headSlamStartTransform_;
		headTransform_.translate = Vector3Math::Lerp(headSlamStartTransform_.translate, headHitBaseTransform_.translate, t);
		headTransform_.translate.y += std::sin(std::numbers::pi_v<float> * t) * kHeadSlamHopHeight;
		headTransform_.rotation = QuaternionMath::Slerp(headSlamStartTransform_.rotation, headHitBaseTransform_.rotation, t);
		if (t >= 1.0f) {
			headTransform_ = headHitBaseTransform_;
			isHeadFallImpact_ = true;
			headSlamImpactPosition_ = worldTransform_.translate;
			isHeadSlamImpactRequested_ = true;
			headHitReactionTimer_ = 0.0f;
			headHitReactionPhase_ = HeadHitReactionPhase::kRecover;
		}

		return;
	}

	if (headHitReactionPhase_ == HeadHitReactionPhase::kIntroJumpSpin) {
		const float t = std::clamp(headHitReactionTimer_ / (std::max)(kIntroJumpSpinTime, 0.01f), 0.0f, 1.0f);
		headTransform_ = headHitBaseTransform_;
		headTransform_.translate.y += std::sin(std::numbers::pi_v<float> * t) * kIntroJumpHeight;
		headTransform_.rotation = QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, std::numbers::pi_v<float> * 2.0f * t);
		if (!hasIntroHandsStarted_ && t >= std::clamp(kIntroHandsStartTiming, 0.0f, 1.0f)) {
			hasIntroHandsStarted_ = true;
			StartHandsEntrance();
		}

		if (t >= 1.0f) {
			headTransform_ = headHitBaseTransform_;
			headHitReactionTimer_ = 0.0f;
			headHitReactionPhase_ = HeadHitReactionPhase::kIntroWaitHands;
		}

		return;
	}

	if (headHitReactionPhase_ == HeadHitReactionPhase::kIntroWaitHands) {
		headTransform_ = headHitBaseTransform_;
		if (!isHandsEntranceActive_) {
			StartKomaSpawn();
			headHitReactionPhase_ = HeadHitReactionPhase::kIntroWaitKoma;
		}

		return;
	}

	if (headHitReactionPhase_ == HeadHitReactionPhase::kIntroWaitKoma) {
		if (spawnPhase_ == SpawnPhase::kComplete) {
			headHitReactionPhase_ = HeadHitReactionPhase::kInactive;
			isInitialBattleSequenceActive_ = false;
			isBattleStartWaiting_ = true;
		}

		return;
	}

	// 叩きつけ後、姿勢を正した状態を一拍見せてからコマを生やす。
	headTransform_ = headHitBaseTransform_;
	if (headHitReactionTimer_ >= kHeadSlamRecoveryTime) {
		if (isInitialBattleSequenceActive_) {
			headHitReactionTimer_ = 0.0f;
			headHitReactionPhase_ = HeadHitReactionPhase::kIntroJumpSpin;
		} else if (isDefeated_) {
			headHitReactionPhase_ = HeadHitReactionPhase::kInactive;
			isDefeatRequested_ = true;
		} else {
			headHitReactionPhase_ = HeadHitReactionPhase::kInactive;
			StartKomaSpawn();
		}

	}

}

// ============================================================
// 討伐演出
// ============================================================

void Boss::StartFinalStagger(const Vector3& direction) {
	StopFistAttack();
	StartHandsFall();
	finalDefeatDirection_ = direction;
	finalDefeatDirection_.y = 0.0f;
	finalDefeatDirection_ = Vector3Math::NormalizeWithFallback(finalDefeatDirection_, { 0.0f, 0.0f, 1.0f });
	finalDefeatStartTransform_ = headTransform_;
	finalDefeatTargetTransform_ = headTransform_;
	const float edgeRadius = (std::max)(0.0f, arenaRadius_ - kFinalStaggerEdgeInset);
	finalDefeatTargetTransform_.translate = arenaCenter_ + finalDefeatDirection_ * edgeRadius;
	finalDefeatTargetTransform_.translate.y = headTransform_.translate.y;
	finalDefeatTimer_ = 0.0f;
	finalDefeatPhase_ = FinalDefeatPhase::kStaggerLaunch;
	headCollider_.SetEnabled(false);
	blockingCollider_.SetEnabled(false);
}

void Boss::StartFinalLaunch(const Vector3& direction) {
	// 最後は攻撃位置に関係なく、ステージ中央から見て外側へ飛ばす。
	finalDefeatDirection_ = headTransform_.translate - arenaCenter_;
	finalDefeatDirection_.y = 0.0f;
	Vector3 fallbackDirection = direction;
	fallbackDirection.y = 0.0f;
	finalDefeatDirection_ = Vector3Math::NormalizeWithFallback(
		finalDefeatDirection_,
		Vector3Math::NormalizeWithFallback(fallbackDirection, { 0.0f, 0.0f, 1.0f }));
	finalDefeatStartTransform_ = headTransform_;
	finalDefeatTimer_ = 0.0f;
	finalDefeatPhase_ = FinalDefeatPhase::kFinalLaunch;
	hasDefeatStarEmitted_ = false;
	isDefeatHeadHidden_ = false;
	headCollider_.SetEnabled(false);
	blockingCollider_.SetEnabled(false);
	isAttackHit_ = true;
}

void Boss::UpdateFinalDefeat() {
	finalDefeatTimer_ += GetDeltaTime();
	if (finalDefeatPhase_ == FinalDefeatPhase::kStaggerLaunch) {
		const float t = std::clamp(finalDefeatTimer_ / (std::max)(kFinalStaggerTime, 0.01f), 0.0f, 1.0f);
		const float easeOut = Ease::OutQuad(t);
		headTransform_ = finalDefeatStartTransform_;
		headTransform_.translate = Vector3Math::Lerp(finalDefeatStartTransform_.translate, finalDefeatTargetTransform_.translate, easeOut);
		headTransform_.rotation = QuaternionMath::AxisAngle({ -finalDefeatDirection_.z, 0.0f, finalDefeatDirection_.x }, -kFinalBalanceTiltAngle * 0.45f * easeOut);
		if (t >= 1.0f) {
			finalDefeatStartTransform_ = headTransform_;
			finalDefeatStartTransform_.translate.y += kFinalBalanceHeightOffset;
			headTransform_ = finalDefeatStartTransform_;
			finalDefeatTimer_ = 0.0f;
			finalDefeatPhase_ = FinalDefeatPhase::kBalance;
			headCollider_.SetEnabled(true);
			ConfigureBlockingCollider();
		}

		return;
	}

	if (finalDefeatPhase_ == FinalDefeatPhase::kBalance) {
		const float angle = finalDefeatTimer_ * kFinalBalanceFrequency;
		headTransform_ = finalDefeatStartTransform_;
		// 正面の向きは変えず、斜めの縁で踏ん張るように前後・左右の傾きを組み合わせる。
		headTransform_.translate += Vector3{ std::cos(angle), 0.0f, std::sin(angle) } * kFinalBalanceAmplitude;
		const Quaternion pitch = QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, std::sin(angle) * kFinalBalanceTiltAngle);
		const Quaternion roll = QuaternionMath::AxisAngle({ 0.0f, 0.0f, 1.0f }, std::cos(angle) * kFinalBalanceTiltAngle);
		headTransform_.rotation = roll * pitch;
		ConfigureBlockingCollider();
		return;
	}

	const float t = std::clamp(finalDefeatTimer_ / (std::max)(kFinalLaunchTime, 0.01f), 0.0f, 1.0f);
	headTransform_ = finalDefeatStartTransform_;
	headTransform_.translate += finalDefeatDirection_ * (kFinalLaunchSpeed * finalDefeatTimer_);
	headTransform_.rotation = QuaternionMath::AxisAngle({ -finalDefeatDirection_.z, 0.0f, finalDefeatDirection_.x }, -finalDefeatTimer_ * 12.0f);
	// 奥へ飛んでいく印象を作るため、飛距離に合わせて見た目を小さくする。
	const float scale = std::lerp(1.0f, 0.01f, t);
	headTransform_.scale = { scale, scale, scale };
	if (!hasDefeatStarEmitted_ && t >= 0.86f) {
		defeatStarPosition_ = headTransform_.translate;
		isDefeatStarRequested_ = true;
		hasDefeatStarEmitted_ = true;
		isDefeatHeadHidden_ = true;
	}

	if (finalDefeatTimer_ >= kFinalLaunchTime + kFinalStarWaitTime) {
		isDefeated_ = true;
		isDefeatRequested_ = true;
	}

}

void Boss::BeginKomaRise() {
	const size_t index = spawnedKomaCount_;
	isKomaSpawnImpact_ = true;
	isKomaVisible_[index] = true;

	for (size_t i = 0; i < index; ++i) {
		komaStartPositions_[i] = komaTransforms_[i].translate;
	}

	headStartPosition_ = headTransform_.translate;

	komaTransforms_[index] = Transform::Identity();
	komaTransforms_[index].translate = worldTransform_.translate;
	komaTransforms_[index].translate.y -= kKomaHalfHeight;
	komaStartPositions_[index] = komaTransforms_[index].translate;

	spawnTimer_ = 0.0f;
	spawnPhase_ = SpawnPhase::kRising;
}

void Boss::UpdateKomaSpawn() {
	if (spawnPhase_ == SpawnPhase::kHeadOnly || spawnPhase_ == SpawnPhase::kComplete) {
		return;
	}

	spawnTimer_ += GetDeltaTime();
	if (spawnPhase_ == SpawnPhase::kInterval) {
		if (spawnTimer_ >= kSpawnInterval) {
			BeginKomaRise();
		}

		return;
	}

	const float t = std::clamp(spawnTimer_ / kSpawnRiseTime, 0.0f, 1.0f);
	const float riseT = Ease::OutBack(t);
	const size_t index = spawnedKomaCount_;

	for (size_t i = 0; i < index; ++i) {
		komaTransforms_[i].translate = komaStartPositions_[i] + Vector3{ 0.0f, kKomaHeight * riseT, 0.0f };
	}

	const Vector3 bottomTarget = worldTransform_.translate + Vector3{ 0.0f, kKomaHalfHeight, 0.0f };
	komaTransforms_[index].translate = Vector3Math::Lerp(komaStartPositions_[index], bottomTarget, riseT);
	headTransform_.translate = headStartPosition_ + Vector3{ 0.0f, kKomaHeight * riseT, 0.0f };
	headCollider_.SetOffset(headTransform_.translate - worldTransform_.translate + Vector3{ 0.0f, kHeadCenterFromOrigin, 0.0f });

	if (t < 1.0f) {
		return;
	}

	++spawnedKomaCount_;
	if (spawnedKomaCount_ >= activeKomaCount_) {
		SetStackedState();
	} else {
		ConfigureBlockingCollider();
		spawnTimer_ = 0.0f;
		spawnPhase_ = SpawnPhase::kInterval;
	}

}

// ============================================================
// コマの吹き飛びと落下
// ============================================================

void Boss::UpdateKomaStates() {
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		if (komaStates_[i] == KomaState::kLaunched) {
			Vector3 horizontalOffset = komaTransforms_[i].translate - arenaCenter_;
			horizontalOffset.y = 0.0f;
			if (Vector3Math::Length(horizontalOffset) >= arenaRadius_) {
				komaVelocities_[i].y += kKomaLaunchGravity * GetDeltaTime();
			}

			komaTransforms_[i].translate += komaVelocities_[i] * GetDeltaTime();
			komaColliders_[i].SetOffset(komaTransforms_[i].translate - worldTransform_.translate);
			if (shotKomaIndex_ == i && isShotKomaReflected_) {
				Vector3 toBoss = worldTransform_.translate - komaTransforms_[i].translate;
				toBoss.y = 0.0f;
				if (Vector3Math::Length(toBoss) <= kKomaRadius * 2.0f) {
					HitBossWithReflectedKoma(i);
					return;
				}

			}

			horizontalOffset = komaTransforms_[i].translate - arenaCenter_;
			horizontalOffset.y = 0.0f;
			if (Vector3Math::Length(horizontalOffset) >= arenaRadius_ + kKomaDespawnDistance || komaTransforms_[i].translate.y < -10.0f) {
				komaStates_[i] = KomaState::kHidden;
				isKomaVisible_[i] = false;
				komaColliders_[i].SetEnabled(false);
				komaColliders_[i].SetLayer(CollisionLayer_BossBody);
				komaColliders_[i].SetMask(CollisionLayer_PlayerAttack);
				if (shotKomaIndex_ == i) {
					CancelKomaShotPreparation();
					shotKomaIndex_ = kMaxKomaCount;
					isShotKomaReflected_ = false;
				}

			}

		} else if (komaStates_[i] == KomaState::kFalling) {
			UpdateFallingKoma(i);
		}

	}

	if (isHeadFalling_) {
		UpdateFallingHead();
	}

	if (pendingStackFallLaunchIndex_ >= activeKomaCount_ || komaStates_[pendingStackFallLaunchIndex_] != KomaState::kLaunched) {
		return;
	}

	Vector3 supportOffset = komaTransforms_[pendingStackFallLaunchIndex_].translate - worldTransform_.translate;
	supportOffset.y = 0.0f;
	if (Vector3Math::Length(supportOffset) >= kKomaSupportReleaseDistance) {
		StartPendingStackFall();
	}

}

void Boss::LaunchKoma(size_t index, const Vector3& direction) {
	Vector3 launchDirection = direction;
	launchDirection.y = 0.0f;
	launchDirection = Vector3Math::NormalizeWithFallback(launchDirection, { 0.0f, 0.0f, 1.0f });

	komaStates_[index] = KomaState::kLaunched;
	komaVelocities_[index] = launchDirection * kKomaLaunchSpeed;
	komaColliders_[index].SetEnabled(false);

	// 飛ばしたコマが真下から抜けるまで、上段はその場に残す。
	// 待機中に別段を殴れないよう、上段と頭のColliderだけ先に止める。
	for (size_t i = index + 1; i < activeKomaCount_; ++i) {
		if (komaStates_[i] == KomaState::kStacked) {
			komaColliders_[i].SetEnabled(false);
		}

	}

	headCollider_.SetEnabled(false);
	pendingStackFallLaunchIndex_ = index;
}

void Boss::StartPendingStackFall() {
	const size_t launchedIndex = pendingStackFallLaunchIndex_;
	pendingStackFallLaunchIndex_ = kMaxKomaCount;

	// 支えが外れた瞬間、上のコマ群と頭を同時に1段落とす。
	for (size_t i = launchedIndex + 1; i < activeKomaCount_; ++i) {
		if (komaStates_[i] == KomaState::kStacked) {
			StartFallingKoma(i, 0.0f);
		}

	}

	StartFallingHead(0.0f);
}

void Boss::StartFallingKoma(size_t index, float delay) {
	komaStates_[index] = KomaState::kFalling;
	komaColliders_[index].SetEnabled(false);
	komaFallingMotions_[index] = { delay, 0.0f, komaTransforms_[index].translate.y, komaTransforms_[index].translate.y - kKomaHeight };
}

void Boss::StartFallingHead(float delay) {
	isHeadFalling_ = true;
	headCollider_.SetEnabled(false);
	headFallingMotion_ = { delay, 0.0f, headTransform_.translate.y, headTransform_.translate.y - kKomaHeight };
}

void Boss::UpdateFallingKoma(size_t index) {
	FallingMotion& motion = komaFallingMotions_[index];
	motion.elapsedTime += GetDeltaTime();
	if (motion.elapsedTime < motion.delay) {
		return;
	}

	const float t = std::clamp((motion.elapsedTime - motion.delay) / kKomaFallTime, 0.0f, 1.0f);
	const float fallT = Ease::OutBack(t);
	komaTransforms_[index].translate.y = std::lerp(motion.startY, motion.targetY, fallT);
	if (t >= 1.0f) {
		komaTransforms_[index].translate.y = motion.targetY;
		komaStates_[index] = KomaState::kStacked;
		komaColliders_[index].SetOffset(komaTransforms_[index].translate - worldTransform_.translate);
		komaColliders_[index].SetEnabled(true);
	}

}

void Boss::UpdateFallingHead() {
	headFallingMotion_.elapsedTime += GetDeltaTime();
	if (headFallingMotion_.elapsedTime < headFallingMotion_.delay) {
		return;
	}

	const float t = std::clamp((headFallingMotion_.elapsedTime - headFallingMotion_.delay) / kKomaFallTime, 0.0f, 1.0f);
	const float fallT = Ease::OutBack(t);
	headTransform_.translate.y = std::lerp(headFallingMotion_.startY, headFallingMotion_.targetY, fallT);
	headCollider_.SetOffset(headTransform_.translate - worldTransform_.translate + Vector3{ 0.0f, kHeadCenterFromOrigin, 0.0f });
	if (!headFallingMotion_.isImpactNotified && t >= kHeadFallShakeTiming) {
		isHeadFallImpact_ = true;
		headFallingMotion_.isImpactNotified = true;
	}

	if (t >= 1.0f) {
		headTransform_.translate.y = headFallingMotion_.targetY;
		headCollider_.SetEnabled(true);
		isHeadFalling_ = false;
		ConfigureBlockingCollider();
	}

}

size_t Boss::GetLowestStackedKomaIndex() const {
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		if (komaStates_[i] == KomaState::kStacked) {
			return i;
		}

	}

	return activeKomaCount_;
}

void Boss::ConfigureBlockingCollider() {
	const float topY = headTransform_.translate.y - worldTransform_.translate.y + kHeadCenterFromOrigin + kHeadHalfHeight;
	blockingCollider_.SetShape(std::make_unique<CylinderShape>(2.0f, topY * 0.5f));
	Vector3 offset = headTransform_.translate - worldTransform_.translate;
	offset.y = topY * 0.5f;
	blockingCollider_.SetOffset(offset);
	blockingCollider_.SetEnabled(true);
	// 頭だけが端へ移動する討伐演出でも、見た目と攻撃対象を同じ位置に保つ。
	headCollider_.SetOffset(headTransform_.translate - worldTransform_.translate + Vector3{ 0.0f, kHeadCenterFromOrigin, 0.0f });
}

void Boss::EnableStackColliders(bool enabled) {
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		komaColliders_[i].SetOffset(komaTransforms_[i].translate - worldTransform_.translate);
		komaColliders_[i].SetEnabled(enabled);
	}

	headCollider_.SetOffset(headTransform_.translate - worldTransform_.translate + Vector3{ 0.0f, kHeadCenterFromOrigin, 0.0f });
	headCollider_.SetEnabled(enabled);
}

// ============================================================
// 仮の球型拳攻撃
// ============================================================

void Boss::BeginFistRaise() {
	if (!playerTransform_) {
		return;
	}

	fistAttackPhase_ = FistAttackPhase::kRaise;
	attackingHandIndex_ = nextAttackHandIndex_;
	nextAttackHandIndex_ = (nextAttackHandIndex_ + 1) % kHandCount;
	Hand& attackingHand = hands_[attackingHandIndex_];
	attackingHand.isReturning = false;
	fistAttackTimer_ = 0.0f;
	fistStartPosition_ = attackingHand.transform.translate;
	attackingHand.collider.SetEnabled(false);
	isFistTargetMarkerVisible_ = false;
}

NodeState Boss::UpdateFistAttack() {
	if (!playerTransform_) {
		StopFistAttack();
		return NodeState::Failure;
	}

	if (fistAttackPhase_ == FistAttackPhase::kInactive) {
		BeginFistRaise();
	}

	Hand& attackingHand = hands_[attackingHandIndex_];
	Transform& fistTransform = attackingHand.transform;
	Collider& fistCollider = attackingHand.collider;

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
			fistCollider.SetEnabled(false);
			isFistTargetMarkerVisible_ = false;
			shockWaveRequestPosition_ = fistSlamTarget_;
			isShockWaveRequested_ = true;
		}

		break;
	}

	case FistAttackPhase::kImpactWait:
		// 着地位置に残して、叩きつけた重さを見せてから戻す。
		fistTransform.translate = fistSlamTarget_;
		SmoothHandRotation(fistTransform, QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, -0.5f * std::numbers::pi_v<float>));
		fistCollider.SetEnabled(false);
		if (fistAttackTimer_ >= kFistImpactWaitTime) {
			fistAttackPhase_ = FistAttackPhase::kCooldown;
			fistAttackTimer_ = 0.0f;
			StartHandReturn(attackingHandIndex_);
		}

		break;
	case FistAttackPhase::kCooldown:
		fistCollider.SetEnabled(false);
		if (fistAttackTimer_ >= kFistCooldownTime) {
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
	Hand& attackingHand = hands_[attackingHandIndex_];
	attackingHand.isReturning = false;
	fistAttackTimer_ = 0.0f;
	fistStartPosition_ = attackingHand.transform.translate;

	rocketPunchChargePosition_ = GetRocketPunchChargePosition();
	attackingHand.collider.SetEnabled(false);
	isFistTargetMarkerVisible_ = false;
	isRocketPunchTelegraphVisible_ = false;
}

NodeState Boss::UpdateRocketPunch() {
	if (!playerTransform_) {
		StopFistAttack();
		return NodeState::Failure;
	}

	if (rocketPunchPhase_ == RocketPunchPhase::kInactive) {
		BeginRocketPunch();
	}

	Hand& attackingHand = hands_[attackingHandIndex_];
	Transform& fistTransform = attackingHand.transform;
	Collider& fistCollider = attackingHand.collider;
	fistAttackTimer_ += GetDeltaTime();
	switch (rocketPunchPhase_) {
	case RocketPunchPhase::kLower:
	{
		const float t = std::clamp(fistAttackTimer_ / (std::max)(kRocketPunchLowerTime, 0.01f), 0.0f, 1.0f);
		rocketPunchChargePosition_ = GetRocketPunchChargePosition();
		fistTransform.translate = Vector3Math::Lerp(fistStartPosition_, rocketPunchChargePosition_, t);
		SmoothHandRotation(fistTransform, GetHandIdleRotation(attackingHandIndex_));
		if (t >= 1.0f) {
			rocketPunchDirection_ = playerTransform_->translate - rocketPunchChargePosition_;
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
		const float t = std::clamp(fistAttackTimer_ / (std::max)(kRocketPunchChargeTime, 0.01f), 0.0f, 1.0f);
		const float shake = std::sin(fistAttackTimer_ * kFistShakeFrequency) * kRocketPunchChargeShake;
		rocketPunchChargePosition_ = GetRocketPunchChargePosition();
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
		if (fistAttackTimer_ >= kRocketPunchImpactWaitTime) {
			rocketPunchPhase_ = RocketPunchPhase::kCooldown;
			fistAttackTimer_ = 0.0f;
			StartHandReturn(attackingHandIndex_);
		}

		break;
	case RocketPunchPhase::kCooldown:
		fistCollider.SetEnabled(false);
		// 次の攻撃に移らず、突き抜けた手が定位置へ戻り切ってから完了する。
		if (fistAttackTimer_ >= kRocketPunchCooldownTime && !attackingHand.isReturning) {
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
	if (phaseIndex_ < 2) {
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
	if (phaseIndex_ < 1) {
		return NodeState::Failure;
	}

	return UpdateScriptedAttack(static_cast<int32_t>(ScriptedAttackType::kPincer));
}

NodeState Boss::UpdateTripleShockWave() {
	if (phaseIndex_ < 1) {
		return NodeState::Failure;
	}

	return UpdateScriptedAttack(static_cast<int32_t>(ScriptedAttackType::kTripleShockWave));
}

NodeState Boss::UpdateOrbitHandsAttack() {
	if (phaseIndex_ < 2) {
		return NodeState::Failure;
	}

	return UpdateScriptedAttack(static_cast<int32_t>(ScriptedAttackType::kOrbitHands));
}

NodeState Boss::UpdateChaseBlockAttack() {
	if (phaseIndex_ < 3) {
		return NodeState::Failure;
	}

	return UpdateScriptedAttack(static_cast<int32_t>(ScriptedAttackType::kChaseBlock));
}

//=============両手攻撃=============

void Boss::BeginScriptedAttack(int32_t attackType) {
	scriptedAttackType_ = static_cast<ScriptedAttackType>(attackType);
	scriptedAttackPhase_ = ScriptedAttackPhase::kPrepare;
	scriptedAttackTimer_ = 0.0f;
	scriptedCount_ = 0;
	for (size_t i = 0; i < kHandCount; ++i) {
		hands_[i].isReturning = false;
		hands_[i].collider.SetEnabled(false);
		scriptedStartTransforms_[i] = hands_[i].transform;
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
	const float prepareT = std::clamp(scriptedAttackTimer_ / (std::max)(kPatternPrepareTime, 0.01f), 0.0f, 1.0f);

	if (scriptedAttackPhase_ == ScriptedAttackPhase::kPrepare) {
		for (size_t i = 0; i < kHandCount; ++i) {
			Vector3 preparePosition = scriptedTarget_;
			const float side = i == 0 ? -1.0f : 1.0f;
			switch (scriptedAttackType_) {
			case ScriptedAttackType::kPincer:
				preparePosition += right * side * kPincerDistance;
				break;
			case ScriptedAttackType::kTripleShockWave:
				preparePosition = scriptedTarget_ + right * side * 1.6f + Vector3{ 0.0f, kFistRaiseHeight, 0.0f };
				break;
			case ScriptedAttackType::kOrbitHands:
				preparePosition = worldTransform_.translate + right * side * kOrbitHandRadius + Vector3{ 0.0f, kFistRadius, 0.0f };
				break;
			case ScriptedAttackType::kChaseBlock:
				preparePosition = scriptedTarget_ + right * side * 4.0f;
				break;
			default:
				break;
			}

			hands_[i].transform.translate = Vector3Math::Lerp(scriptedStartTransforms_[i].translate, preparePosition, prepareT);
			SmoothHandRotation(hands_[i].transform, GetHandFacingRotation(scriptedTarget_ - preparePosition));
		}

		fistTargetMarkerPosition_ = scriptedTarget_;
		fistTargetMarkerPosition_.y = 0.03f;
		isFistTargetMarkerVisible_ = scriptedAttackType_ != ScriptedAttackType::kOrbitHands;
		if (prepareT >= 1.0f) {
			scriptedAttackPhase_ = ScriptedAttackPhase::kAttack;
			scriptedAttackTimer_ = 0.0f;
			for (size_t i = 0; i < kHandCount; ++i) {
				scriptedStartTransforms_[i] = hands_[i].transform;
			}

		}

		UpdateFistColliders();
		return NodeState::Running;
	}

	if (scriptedAttackPhase_ == ScriptedAttackPhase::kAttack) {
		const float attackDuration = scriptedAttackType_ == ScriptedAttackType::kOrbitHands ? kOrbitHandTime :
			scriptedAttackType_ == ScriptedAttackType::kChaseBlock ? kChaseTime : kPatternAttackTime;
		const float t = std::clamp(scriptedAttackTimer_ / (std::max)(attackDuration, 0.01f), 0.0f, 1.0f);
		for (size_t i = 0; i < kHandCount; ++i) {
			const float side = i == 0 ? -1.0f : 1.0f;
			Vector3 targetPosition = scriptedTarget_;
			switch (scriptedAttackType_) {
			case ScriptedAttackType::kPincer:
				targetPosition += right * side * 0.35f;
				hands_[i].collider.SetEnabled(t >= 0.35f);
				break;
			case ScriptedAttackType::kTripleShockWave:
				targetPosition += right * side * 1.6f;
				hands_[i].collider.SetEnabled(t >= 0.55f);
				break;
			case ScriptedAttackType::kOrbitHands:
			{
				const float angle = t * 2.0f * std::numbers::pi_v<float> + (i == 0 ? 0.0f : std::numbers::pi_v<float>);
				targetPosition = worldTransform_.translate + Vector3{ std::cos(angle) * kOrbitHandRadius, kFistRadius, std::sin(angle) * kOrbitHandRadius };
				hands_[i].collider.SetEnabled(true);
				break;
			}

			case ScriptedAttackType::kChaseBlock:
				if (i == 0) {
					targetPosition = playerTransform_->translate;
					targetPosition.y = kFistRadius;
				} else {
					targetPosition = playerTransform_->translate + scriptedDirection_ * 3.2f;
					targetPosition.y = kFistRadius;
				}

				hands_[i].collider.SetEnabled(t >= 0.2f);
				break;
			default:
				break;
			}

			const float moveT = scriptedAttackType_ == ScriptedAttackType::kChaseBlock ? 1.0f - std::exp(-7.0f * GetDeltaTime()) : Ease::InQuad(t);
			hands_[i].transform.translate = Vector3Math::Lerp(hands_[i].transform.translate, targetPosition, moveT);
			SmoothHandRotation(hands_[i].transform, GetHandFacingRotation(targetPosition - hands_[i].transform.translate));
		}

		if (t >= 1.0f) {
			for (Hand& hand : hands_) {
				hand.collider.SetEnabled(false);
			}

			if (scriptedAttackType_ == ScriptedAttackType::kTripleShockWave) {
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
		if (scriptedAttackType_ == ScriptedAttackType::kTripleShockWave && scriptedCount_ < 3 && scriptedAttackTimer_ >= kTripleShockWaveInterval * static_cast<float>(scriptedCount_)) {
			shockWaveRequestPosition_ = scriptedTarget_;
			isShockWaveRequested_ = true;
			++scriptedCount_;
		}

		const float waitTime = scriptedAttackType_ == ScriptedAttackType::kTripleShockWave ? kTripleShockWaveInterval * 3.0f : kPatternWaitTime;
		if (scriptedAttackTimer_ >= waitTime) {
			FinishScriptedAttack();
		}

		return NodeState::Running;
	}

	if (scriptedAttackPhase_ == ScriptedAttackPhase::kReturn) {
		if (!hands_[0].isReturning && !hands_[1].isReturning) {
			scriptedAttackType_ = ScriptedAttackType::kNone;
			attackIntervalTimer_ = kAttackInterval;
			return NodeState::Success;
		}

	}

	return NodeState::Running;
}

void Boss::FinishScriptedAttack() {
	isFistTargetMarkerVisible_ = false;
	for (Hand& hand : hands_) {
		hand.collider.SetEnabled(false);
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
}

NodeState Boss::UpdateKomaShotAttack() {
	if (!playerTransform_ || GetStackedKomaCount() < 3) {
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
	}

	komaShotPrepareTimer_ += GetDeltaTime();
	Vector3 launchDirection = komaShotTarget_ - komaTransforms_[shotKomaIndex_].translate;
	launchDirection.y = 0.0f;
	launchDirection = Vector3Math::NormalizeWithFallback(launchDirection, { 0.0f, 0.0f, 1.0f });

	// 最下段からステージを横断して場外まで届く長さで、発射方向を先に見せる。
	attackTelegraphLength_ = arenaRadius_ * 2.0f + kKomaDespawnDistance;
	rocketPunchDirection_ = launchDirection;
	rocketPunchTelegraphPosition_ = komaTransforms_[shotKomaIndex_].translate + launchDirection * (attackTelegraphLength_ * 0.5f);
	rocketPunchTelegraphPosition_.y = kRocketPunchTelegraphGroundHeight;
	isRocketPunchTelegraphVisible_ = true;
	if (komaShotPrepareTimer_ < kKomaShotPrepareTime) {
		return NodeState::Running;
	}

	LaunchKoma(shotKomaIndex_, launchDirection);
	komaVelocities_[shotKomaIndex_] = launchDirection * kKomaShotSpeed;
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
	isShotKomaReflected_ = true;
	komaColliders_[index].SetLayer(CollisionLayer_PlayerAttack);
	komaColliders_[index].SetMask(CollisionLayer_BossBody);
	isAttackHit_ = true;
}

void Boss::HitBossWithReflectedKoma(size_t index) {
	const size_t lowestIndex = GetLowestStackedKomaIndex();
	if (lowestIndex < activeKomaCount_) {
		Vector3 incomingDirection = komaVelocities_[index];
		incomingDirection.y = 0.0f;
		incomingDirection = Vector3Math::NormalizeWithFallback(incomingDirection, { 0.0f, 0.0f, 1.0f });

		const float splitAngle = kKomaCollisionSplitAngle * std::numbers::pi_v<float> / 180.0f;
		const Vector3 hitKomaDirection = QuaternionMath::RotateVector(
			QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, splitAngle), incomingDirection);
		const Vector3 reflectedKomaDirection = QuaternionMath::RotateVector(
			QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, -splitAngle), incomingDirection);

		// 衝突した2枚を進行方向から左右へ分け、ぶつかった手応えを見せる。
		LaunchKoma(lowestIndex, hitKomaDirection);
		komaVelocities_[index] = reflectedKomaDirection * kKomaLaunchSpeed;
		komaHitEffectPosition_ = komaTransforms_[index].translate;
		komaHitEffectDirection_ = -incomingDirection;
		isKomaHitEffect_ = true;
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
	fistAttackPhase_ = FistAttackPhase::kInactive;
	rocketPunchPhase_ = RocketPunchPhase::kInactive;
	scriptedAttackType_ = ScriptedAttackType::kNone;
	comboCount_ = 0;
	CancelKomaShotPreparation();
	isRocketPunchTelegraphVisible_ = false;
	for (Hand& hand : hands_) {
		hand.collider.SetEnabled(false);
	}

	isFistTargetMarkerVisible_ = false;
}

void Boss::UpdateFistColliders() {
	for (Hand& hand : hands_) {
		hand.transform.scale = { kFistRadius, kFistRadius, kFistRadius };
		hand.collider.SetOffset(hand.transform.translate - worldTransform_.translate);
		hand.bodyCollider.SetOffset(hand.transform.translate - worldTransform_.translate);
	}

}

void Boss::UpdateHandFormation() {
	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		const bool isSlamAttacking = fistAttackPhase_ != FistAttackPhase::kInactive && i == attackingHandIndex_;
		const bool isRocketPunchAttacking = rocketPunchPhase_ != RocketPunchPhase::kInactive && i == attackingHandIndex_;
		const bool isAttacking = isSlamAttacking || isRocketPunchAttacking || scriptedAttackType_ != ScriptedAttackType::kNone;
		if (hand.isEntering || hand.isReturning || hand.isFalling || hand.isFallen || isAttacking) {
			continue;
		}

		hand.homePosition = GetHandHomePosition(i);
		const float followT = 1.0f - std::exp(-kHandFollowSpeed * GetDeltaTime());
		hand.transform.translate = Vector3Math::Lerp(hand.transform.translate, hand.homePosition, followT);
		SmoothHandRotation(hand.transform, GetHandIdleRotation(i));
	}

	UpdateFistColliders();
}

void Boss::StartHandsEntrance() {
	isHandsEntranceActive_ = true;
	areHandsVisible_ = true;
	isBattleStartWaiting_ = false;
	handEntranceTimer_ = 0.0f;
	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		hand.isEntering = true;
		hand.isReturning = false;
		hand.homePosition = GetHandHomePosition(i);
		Vector3 outward = hand.homePosition - displayTransform_.translate;
		outward.y = 0.0f;
		outward = Vector3Math::NormalizeWithFallback(outward, { i == 0 ? -1.0f : 1.0f, 0.0f, 0.0f });

		hand.entranceStartPosition = hand.homePosition + outward * kHandEntranceDistance;
		hand.entranceStartPosition.y += kHandEntranceHeight;
		hand.transform.translate = hand.entranceStartPosition;
		hand.transform.rotation = GetHandFacingRotation(hand.homePosition - hand.entranceStartPosition);
		hand.collider.SetEnabled(false);
	}

}

void Boss::UpdateHandsEntrance() {
	if (!isHandsEntranceActive_) {
		return;
	}

	handEntranceTimer_ += GetDeltaTime();
	const float t = std::clamp(handEntranceTimer_ / (std::max)(kHandEntranceTime, 0.01f), 0.0f, 1.0f);
	const float easeOut = Ease::OutCubic(t);
	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		hand.homePosition = GetHandHomePosition(i);
		hand.transform.translate = Vector3Math::Lerp(hand.entranceStartPosition, hand.homePosition, easeOut);
		SmoothHandRotation(hand.transform, GetHandIdleRotation(i));
	}

	if (t >= 1.0f) {
		isHandsEntranceActive_ = false;
		if (!isInitialBattleSequenceActive_) {
			isBattleStartWaiting_ = true;
		}

		for (Hand& hand : hands_) {
			hand.isEntering = false;
			hand.transform.translate = hand.homePosition;
		}

		UpdateFistColliders();
	}

}

void Boss::StartHandReturn() {
	for (size_t i = 0; i < kHandCount; ++i) {
		StartHandReturn(i);
	}

}

void Boss::StartHandReturn(size_t handIndex) {
	assert(handIndex < kHandCount);
	Hand& hand = hands_[handIndex];
	hand.isFalling = false;
	hand.isFallen = false;
	hand.isReturning = true;
	hand.collider.SetEnabled(false);
}

void Boss::UpdateHandReturn() {
	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		if (!hand.isReturning || hand.isFalling) {
			continue;
		}

		// 手は本体の子にはしないが、戻るべき待機位置だけは現在のボス位置を基準にする。
		hand.homePosition = GetHandHomePosition(i);
		const Vector3 toHome = hand.homePosition - hand.transform.translate;
		const float distance = Vector3Math::Length(toHome);
		const float moveDistance = kHandReturnSpeed * GetDeltaTime();
		if (distance <= moveDistance || distance <= 0.0001f) {
			hand.transform.translate = hand.homePosition;
			hand.isReturning = false;
		} else {
			hand.transform.translate += toHome * (moveDistance / distance);
		}

		SmoothHandRotation(hand.transform, GetHandIdleRotation(i));

	}

	UpdateFistColliders();
}

Vector3 Boss::GetHandHomePosition(size_t handIndex) const {
	assert(handIndex < kHandCount);
	// 手の待機位置はワールド軸ではなく、ボスの正面に対する左右で決める。
	// 頭との距離は3段時を基準にし、頭が低くなっても現在の待機高さより下げない。
	const float headHeight = headTransform_.translate.y - displayTransform_.translate.y;
	const float handHeight = (std::max)(kHandMinimumHomeHeight, headHeight - kHandHeadHeightOffsetAtThreeKoma);
	const Vector3 localOffset = { handIndex == 0 ? -3.5f : 3.5f, handHeight, 0.0f };
	return displayTransform_.translate + QuaternionMath::RotateVector(displayTransform_.rotation, localOffset);
}

Quaternion Boss::GetHandIdleRotation(size_t handIndex) const {
	assert(handIndex < kHandCount);
	// 待機中は手首側を少し外へ開き、2つのグローブが平行に並び過ぎないようにする。
	const float yawOffset = handIndex == 0 ? kHandIdleYawOffset : -kHandIdleYawOffset;
	return displayTransform_.rotation * QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, yawOffset);
}

Quaternion Boss::GetHandFacingRotation(const Vector3& direction) const {
	Vector3 horizontalDirection = direction;
	horizontalDirection.y = 0.0f;
	if (Vector3Math::LengthSq(horizontalDirection) <= 0.0001f) {
		return displayTransform_.rotation;
	}

	// rightHand.obj の拳側はローカル -Z。LookRotation の +Z と逆向きにして突進方向へ向ける。
	return QuaternionMath::LookRotation(-Vector3Math::Normalize(horizontalDirection), { 0.0f, 1.0f, 0.0f });
}

void Boss::SmoothHandRotation(Transform& transform, const Quaternion& targetRotation) const {
	const float rotationT = 1.0f - std::exp(-kHandRotationSpeed * GetDeltaTime());
	transform.rotation = QuaternionMath::Slerp(transform.rotation, targetRotation, rotationT);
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
	for (Hand& hand : hands_) {
		hand.isReturning = false;
		hand.isFalling = true;
		hand.isFallen = false;
		hand.fallVelocity = {};
		hand.collider.SetEnabled(false);
	}

	UpdateFistColliders();
}

void Boss::UpdateHandsFall() {
	for (Hand& hand : hands_) {
		if (!hand.isFalling) {
			continue;
		}

		hand.fallVelocity.y += kHandFallGravity * GetDeltaTime();
		hand.transform.translate += hand.fallVelocity * GetDeltaTime();
		if (hand.transform.translate.y <= kFistRadius) {
			hand.transform.translate.y = kFistRadius;
			hand.fallVelocity = {};
			hand.isFalling = false;
			hand.isFallen = true;
		}

	}

	UpdateFistColliders();
}

void Boss::DrawFistTargetMarker() {
	if (!isFistTargetMarkerVisible_) {
		return;
	}

	Transform markerTransform = Transform::Identity();
	markerTransform.scale = { kFistTargetMarkerScale, kFistTargetMarkerScale, kFistTargetMarkerScale };
	markerTransform.rotation = QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, 0.5f * std::numbers::pi_v<float>);
	markerTransform.translate = fistTargetMarkerPosition_;
	fistTargetMarkerSprite_.material_.color = { kFistTargetMarkerColor.x, kFistTargetMarkerColor.y, kFistTargetMarkerColor.z, kFistTargetMarkerAlpha };
	DrawSprite(fistTargetMarkerSprite_, MakeAffineMatrix(markerTransform.scale, markerTransform.rotation, markerTransform.translate), RenderDimension::Render3D);
}

void Boss::DrawRocketPunchTelegraph() {
	if (!isRocketPunchTelegraphVisible_) {
		return;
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
	const float yaw = std::atan2(rocketPunchDirection_.x, rocketPunchDirection_.z);
	const Quaternion groundRotation = QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, 0.5f * std::numbers::pi_v<float>);
	telegraphTransform.rotation = QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, yaw) * groundRotation;
	telegraphTransform.translate = rocketPunchTelegraphPosition_;
	DrawSprite(rocketPunchTelegraphSprite_, MakeAffineMatrix(telegraphTransform.scale, telegraphTransform.rotation, telegraphTransform.translate), RenderDimension::Render3D);
}

float Boss::GetKomaShotBlinkAlpha() const {
	if (!isKomaShotPreparing_) {
		return 1.0f;
	}

	const float progress = std::clamp(komaShotPrepareTimer_ / (std::max)(kKomaShotPrepareTime, 0.01f), 0.0f, 1.0f);
	// 前半はゆっくり、発射直前ほど速く点滅し、最後だけ完全に表示して射出の瞬間を伝える。
	if (progress >= 0.92f) {
		return 1.0f;
	}

	const float blinkSpeed = kKomaShotBlinkStartSpeed + (kKomaShotBlinkEndSpeed - kKomaShotBlinkStartSpeed) * progress;
	const float pulse = std::sin(komaShotPrepareTimer_ * blinkSpeed * 2.0f * std::numbers::pi_v<float>) * 0.5f + 0.5f;
	return 0.18f + pulse * 0.82f;
}

Transform Boss::MakeDisplayTransform(const Transform& transform) const {
	// 討伐中の頭は本体から大きく離れるため、表示もColliderと同じワールドTransformを使う。
	if (finalDefeatPhase_ != FinalDefeatPhase::kNone && &transform == &headTransform_) {
		return transform;
	}

	Transform displayTransform = transform;
	const Vector3 localPosition = transform.translate - worldTransform_.translate;
	displayTransform.translate = displayTransform_.translate + QuaternionMath::RotateVector(displayTransform_.rotation, localPosition);
	displayTransform.rotation = displayTransform_.rotation * transform.rotation;
	return displayTransform;
}

void Boss::ImGuiSetting() {
#ifdef USE_IMGUI
	ImGui::Begin("Boss Setting");
	ImGui::Checkbox("ボスを有効化", &isActive_);
	ImGui::Text("HP: %d / %d", health_, kMaxHealth);
	ImGui::Text("現在のコマ数: %zu", activeKomaCount_);
	if (ImGui::Button("[Debug] HPを1・残りコマを1段にする")) {
		// 討伐演出の確認用に、途中状態を残さず最終盤の山へ組み直す。
		health_ = 1;
		phaseIndex_ = kMaxHealth - 1;
		activeKomaCount_ = 1;
		nextKomaCount_ = 1;
		isAwakened_ = true;
		isDefeated_ = false;
		isDefeatRequested_ = false;
		finalDefeatPhase_ = FinalDefeatPhase::kNone;
		isDefeatHeadHidden_ = false;
		headHitReactionPhase_ = HeadHitReactionPhase::kInactive;
		isHeadFalling_ = false;
		pendingStackFallLaunchIndex_ = kMaxKomaCount;
		StopFistAttack();
		for (size_t i = 0; i < kHandCount; ++i) {
			Hand& hand = hands_[i];
			hand.isFalling = false;
			hand.isFallen = false;
			hand.isReturning = false;
			hand.fallVelocity = {};
			hand.homePosition = GetHandHomePosition(i);
			hand.transform.translate = hand.homePosition;
		}

		areHandsVisible_ = true;
		SetStackedState();
		isActive_ = true;
	}

	if (ImGui::CollapsingHeader("通常移動", ImGuiTreeNodeFlags_DefaultOpen)) {
		const char* movementTypeNames[] = { "直線反射", "中心を周回", "プレイヤーから距離を取る", "プレイヤーを周回" };
		bool isMovementSettingChanged = false;
		ImGui::Text("フェーズごとの移動");
		for (size_t i = 0; i < phaseMovementTypes_.size(); ++i) {
			ImGui::PushID(static_cast<int32_t>(i));
			int32_t movementType = static_cast<int32_t>(phaseMovementTypes_[i]);
			if (ImGui::Combo(("フェーズ" + std::to_string(i + 1)).c_str(), &movementType, movementTypeNames, IM_ARRAYSIZE(movementTypeNames))) {
				phaseMovementTypes_[i] = static_cast<MovementType>(movementType);
				isMovementSettingChanged = true;
				if (i == static_cast<size_t>(phaseIndex_)) {
					movementType_ = phaseMovementTypes_[i];
					ResetMovementState();
				}

			}

			ImGui::PopID();
		}

		isMovementSettingChanged |= ImGui::DragFloat("移動速度", &kMoveSpeed, 0.1f);
		isMovementSettingChanged |= ImGui::DragFloat("攻撃までの移動時間", &kAttackInterval, 0.1f);
		ImGui::Checkbox("反射・逃走範囲を表示", &isMovementBoundaryVisible_);
		if (ImGui::TreeNode("移動パラメータ")) {
			isMovementSettingChanged |= ImGui::DragFloat("反射・逃走範囲の半径", &kBounceMoveRadius, 0.1f);
			isMovementSettingChanged |= ImGui::DragFloat3("周回の基準位置", &kCircleCenter.x, 0.1f);
			isMovementSettingChanged |= ImGui::DragFloat("中心周回の半径", &kCircleMoveRadius, 0.1f);
			isMovementSettingChanged |= ImGui::DragFloat("中心周回の角速度", &kCircleAngularSpeed, 0.01f);
			isMovementSettingChanged |= ImGui::DragFloat("距離を取る距離", &kKeepDistance, 0.1f);
			isMovementSettingChanged |= ImGui::DragFloat("距離を取った後の待機", &kKeepDistanceWaitTime, 0.05f);
			isMovementSettingChanged |= ImGui::DragFloat("プレイヤー周回の距離", &kPlayerOrbitDistance, 0.1f);
			isMovementSettingChanged |= ImGui::DragFloat("プレイヤー周回の角速度", &kPlayerOrbitAngularSpeed, 0.01f);
			ImGui::TreePop();
		}

		if (isMovementSettingChanged) {
			GetGlobalVariables()->SetValue(className, "kMoveSpeed", kMoveSpeed);
			GetGlobalVariables()->SetValue(className, "kAttackInterval", kAttackInterval);
			GetGlobalVariables()->SetValue(className, "kBounceMoveRadius", kBounceMoveRadius);
			GetGlobalVariables()->SetValue(className, "kCircleCenter", kCircleCenter);
			GetGlobalVariables()->SetValue(className, "kCircleMoveRadius", kCircleMoveRadius);
			GetGlobalVariables()->SetValue(className, "kCircleAngularSpeed", kCircleAngularSpeed);
			GetGlobalVariables()->SetValue(className, "kKeepDistance", kKeepDistance);
			GetGlobalVariables()->SetValue(className, "kKeepDistanceWaitTime", kKeepDistanceWaitTime);
			GetGlobalVariables()->SetValue(className, "kPlayerOrbitDistance", kPlayerOrbitDistance);
			GetGlobalVariables()->SetValue(className, "kPlayerOrbitAngularSpeed", kPlayerOrbitAngularSpeed);
			for (size_t i = 0; i < phaseMovementTypes_.size(); ++i) {
				GetGlobalVariables()->SetValue(className, "kPhaseMovementType" + std::to_string(i + 1), static_cast<int32_t>(phaseMovementTypes_[i]));
			}

		}

	}

	if (ImGui::CollapsingHeader("BTデバッグ")) {
		if (ImGui::Button("BT監視モードを開く")) {
			RegisterBehaviorTree("Boss", kBehaviorTreeFilePath);
			BehaviorTreeDebugModeStart("Boss", &behaviorTree_);
		}

	}

	if (ImGui::CollapsingHeader("コマの出現・吹き飛び")) {
		ImGui::DragFloat("出現の間隔", &kSpawnInterval, 0.01f);
		ImGui::DragFloat("出現の上昇時間", &kSpawnRiseTime, 0.01f);
		if (ImGui::DragFloat("コマの吹き飛び速度", &kKomaLaunchSpeed, 0.1f)) {
			GetGlobalVariables()->SetValue(className, "kKomaLaunchSpeed", kKomaLaunchSpeed);
		}

		if (ImGui::DragFloat("支えが外れる距離", &kKomaSupportReleaseDistance, 0.1f)) {
			GetGlobalVariables()->SetValue(className, "kKomaSupportReleaseDistance", kKomaSupportReleaseDistance);
		}

		ImGui::DragFloat("場外での重力", &kKomaLaunchGravity, 0.1f);
		ImGui::DragFloat("消滅までの距離", &kKomaDespawnDistance, 0.1f);
		ImGui::DragFloat("落下開始の遅れ", &kKomaFallDelay, 0.01f);
		ImGui::DragFloat("落下時間", &kKomaFallTime, 0.01f);
		if (ImGui::Button("コマ出現を開始")) {
			StartKomaSpawn();
		}

	}

	if (ImGui::CollapsingHeader("頭を殴られた時の反応")) {
		const bool changed =
			ImGui::DragFloat("のけぞり時間", &kHeadHitKnockbackTime, 0.01f) |
			ImGui::DragFloat("痺れ時間", &kHeadHitStunTime, 0.01f) |
			ImGui::DragFloat("のけぞり距離", &kHeadHitKnockbackDistance, 0.01f) |
			ImGui::DragFloat("のけぞり角度", &kHeadHitTiltAngle, 0.01f) |
			ImGui::DragFloat("痺れの振動幅", &kHeadHitShakeAmplitude, 0.005f) |
			ImGui::DragFloat("痺れの振動速度", &kHeadHitShakeFrequency, 1.0f) |
			ImGui::DragFloat("叩きつけ時間", &kHeadSlamTime, 0.01f) |
			ImGui::DragFloat("姿勢を正した後の間", &kHeadSlamRecoveryTime, 0.01f) |
			ImGui::DragFloat("叩きつけの跳ね上がり", &kHeadSlamHopHeight, 0.01f) |
			ImGui::DragFloat("ノックバック範囲", &kHeadSlamKnockbackRadius, 0.1f) |
			ImGui::DragFloat("ノックバック速度", &kHeadSlamKnockbackSpeed, 0.1f) |
			ImGui::DragFloat("ノックバックの打ち上げ角度", &kHeadSlamKnockbackAngle, 0.01f) |
			ImGui::DragFloat("初回ジャンプ回転時間", &kIntroJumpSpinTime, 0.01f) |
			ImGui::DragFloat("初回ジャンプの高さ", &kIntroJumpHeight, 0.1f) |
			ImGui::DragFloat("ジャンプ中に手を呼ぶタイミング", &kIntroHandsStartTiming, 0.01f);
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kHeadHitKnockbackTime", kHeadHitKnockbackTime);
			GetGlobalVariables()->SetValue(className, "kHeadHitStunTime", kHeadHitStunTime);
			GetGlobalVariables()->SetValue(className, "kHeadHitKnockbackDistance", kHeadHitKnockbackDistance);
			GetGlobalVariables()->SetValue(className, "kHeadHitTiltAngle", kHeadHitTiltAngle);
			GetGlobalVariables()->SetValue(className, "kHeadHitShakeAmplitude", kHeadHitShakeAmplitude);
			GetGlobalVariables()->SetValue(className, "kHeadHitShakeFrequency", kHeadHitShakeFrequency);
			GetGlobalVariables()->SetValue(className, "kHeadSlamTime", kHeadSlamTime);
			GetGlobalVariables()->SetValue(className, "kHeadSlamRecoveryTime", kHeadSlamRecoveryTime);
			GetGlobalVariables()->SetValue(className, "kHeadSlamHopHeight", kHeadSlamHopHeight);
			GetGlobalVariables()->SetValue(className, "kHeadSlamKnockbackRadius", kHeadSlamKnockbackRadius);
			GetGlobalVariables()->SetValue(className, "kHeadSlamKnockbackSpeed", kHeadSlamKnockbackSpeed);
			GetGlobalVariables()->SetValue(className, "kHeadSlamKnockbackAngle", kHeadSlamKnockbackAngle);
			GetGlobalVariables()->SetValue(className, "kIntroJumpSpinTime", kIntroJumpSpinTime);
			GetGlobalVariables()->SetValue(className, "kIntroJumpHeight", kIntroJumpHeight);
			GetGlobalVariables()->SetValue(className, "kIntroHandsStartTiming", kIntroHandsStartTiming);
		}

	}

	if (ImGui::CollapsingHeader("討伐演出", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::Text("最後のHPを削る: 端へ吹き飛び、ふらついて追撃待ち");
		if (ImGui::Button("[Debug] ふらふら状態を再生")) {
			// 頭だけの追撃待ち状態を直接作り、討伐演出を短時間で確認できるようにする。
			StopFistAttack();
			StartHandsFall();
			activeKomaCount_ = 0;
			nextKomaCount_ = 0;
			isKomaVisible_.fill(false);
			komaStates_.fill(KomaState::kHidden);
			for (Collider& collider : komaColliders_) {
				collider.SetEnabled(false);
			}

			spawnPhase_ = SpawnPhase::kHeadOnly;
			SetHeadOnlyTransform();
			headCollider_.SetEnabled(true);
			finalDefeatStartTransform_ = headTransform_;
			finalDefeatStartTransform_.translate.y += kFinalBalanceHeightOffset;
			headTransform_ = finalDefeatStartTransform_;
			finalDefeatTimer_ = 0.0f;
			finalDefeatPhase_ = FinalDefeatPhase::kBalance;
			ConfigureBlockingCollider();
		}

		const bool changed =
			ImGui::DragFloat("端までの吹き飛び時間", &kFinalStaggerTime, 0.01f) |
			ImGui::DragFloat("端からの余白", &kFinalStaggerEdgeInset, 0.1f) |
			ImGui::DragFloat("ふらつき時の高さ", &kFinalBalanceHeightOffset, 0.01f) |
			ImGui::DragFloat("ふらつき幅", &kFinalBalanceAmplitude, 0.01f) |
			ImGui::DragFloat("ふらつき速度", &kFinalBalanceFrequency, 0.1f) |
			ImGui::DragFloat("ふらつき角度", &kFinalBalanceTiltAngle, 0.01f) |
			ImGui::DragFloat("追撃後の吹き飛び時間", &kFinalLaunchTime, 0.01f) |
			ImGui::DragFloat("追撃後の吹き飛び速度", &kFinalLaunchSpeed, 0.5f) |
			ImGui::DragFloat("キラーンを見る時間", &kFinalStarCameraHoldTime, 0.01f) |
			ImGui::DragFloat("キラーン後の余韻時間", &kFinalStarWaitTime, 0.01f) |
			ImGui::DragFloat("手の落下重力", &kHandFallGravity, 0.5f);
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kFinalStaggerTime", kFinalStaggerTime);
			GetGlobalVariables()->SetValue(className, "kFinalStaggerEdgeInset", kFinalStaggerEdgeInset);
			GetGlobalVariables()->SetValue(className, "kFinalBalanceHeightOffset", kFinalBalanceHeightOffset);
			GetGlobalVariables()->SetValue(className, "kFinalBalanceAmplitude", kFinalBalanceAmplitude);
			GetGlobalVariables()->SetValue(className, "kFinalBalanceFrequency", kFinalBalanceFrequency);
			GetGlobalVariables()->SetValue(className, "kFinalBalanceTiltAngle", kFinalBalanceTiltAngle);
			GetGlobalVariables()->SetValue(className, "kFinalLaunchTime", kFinalLaunchTime);
			GetGlobalVariables()->SetValue(className, "kFinalLaunchSpeed", kFinalLaunchSpeed);
			GetGlobalVariables()->SetValue(className, "kFinalStarCameraHoldTime", kFinalStarCameraHoldTime);
			GetGlobalVariables()->SetValue(className, "kFinalStarWaitTime", kFinalStarWaitTime);
			GetGlobalVariables()->SetValue(className, "kHandFallGravity", kHandFallGravity);
		}

	}

	if (ImGui::CollapsingHeader("拳のたたきつけ", ImGuiTreeNodeFlags_DefaultOpen)) {
		const bool changed =
			ImGui::DragFloat("拳の半径", &kFistRadius, 0.01f) |
			ImGui::DragFloat("持ち上げ高さ", &kFistRaiseHeight, 0.1f) |
			ImGui::DragFloat("持ち上げ時間", &kFistRaiseTime, 0.01f) |
			ImGui::DragFloat("位置固定後の予兆時間", &kFistLockOnTime, 0.01f) |
			ImGui::DragFloat("振り下ろし時間", &kFistSlamTime, 0.01f) |
			ImGui::DragFloat("叩きつけ後の余韻時間", &kFistImpactWaitTime, 0.01f) |
			ImGui::DragFloat("次の攻撃までの時間", &kFistCooldownTime, 0.01f) |
			ImGui::DragFloat("予兆の振動幅", &kFistShakeAmplitude, 0.01f) |
			ImGui::DragFloat("予兆の振動速度", &kFistShakeFrequency, 1.0f) |
			ImGui::DragFloat("被弾後の手の帰還速度", &kHandReturnSpeed, 0.1f) |
			ImGui::DragFloat("手の回転補間速度", &kHandRotationSpeed, 0.1f) |
			ImGui::DragFloat("待機時の左右角度", &kHandIdleYawOffset, 0.01f) |
			ImGui::DragFloat("初回登場時間", &kHandEntranceTime, 0.01f) |
			ImGui::DragFloat("初回登場距離", &kHandEntranceDistance, 0.1f) |
			ImGui::DragFloat("初回登場の高さ", &kHandEntranceHeight, 0.1f) |
			ImGui::DragFloat("予兆マーカーの大きさ", &kFistTargetMarkerScale, 0.1f) |
			ImGui::ColorEdit3("予兆マーカーの色", &kFistTargetMarkerColor.x) |
			ImGui::DragFloat("予兆マーカーの透明度", &kFistTargetMarkerAlpha, 0.01f) |
			ImGui::DragInt("拳のダメージ", &kFistDamage, 1.0f);
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kFistRadius", kFistRadius);
			GetGlobalVariables()->SetValue(className, "kFistRaiseHeight", kFistRaiseHeight);
			GetGlobalVariables()->SetValue(className, "kFistRaiseTime", kFistRaiseTime);
			GetGlobalVariables()->SetValue(className, "kFistLockOnTime", kFistLockOnTime);
			GetGlobalVariables()->SetValue(className, "kFistSlamTime", kFistSlamTime);
			GetGlobalVariables()->SetValue(className, "kFistImpactWaitTime", kFistImpactWaitTime);
			GetGlobalVariables()->SetValue(className, "kFistCooldownTime", kFistCooldownTime);
			GetGlobalVariables()->SetValue(className, "kFistShakeAmplitude", kFistShakeAmplitude);
			GetGlobalVariables()->SetValue(className, "kFistShakeFrequency", kFistShakeFrequency);
			GetGlobalVariables()->SetValue(className, "kHandReturnSpeed", kHandReturnSpeed);
			GetGlobalVariables()->SetValue(className, "kHandRotationSpeed", kHandRotationSpeed);
			GetGlobalVariables()->SetValue(className, "kHandIdleYawOffset", kHandIdleYawOffset);
			GetGlobalVariables()->SetValue(className, "kHandEntranceTime", kHandEntranceTime);
			GetGlobalVariables()->SetValue(className, "kHandEntranceDistance", kHandEntranceDistance);
			GetGlobalVariables()->SetValue(className, "kHandEntranceHeight", kHandEntranceHeight);
			GetGlobalVariables()->SetValue(className, "kFistTargetMarkerScale", kFistTargetMarkerScale);
			GetGlobalVariables()->SetValue(className, "kFistTargetMarkerColor", kFistTargetMarkerColor);
			GetGlobalVariables()->SetValue(className, "kFistTargetMarkerAlpha", kFistTargetMarkerAlpha);
			GetGlobalVariables()->SetValue(className, "kFistDamage", kFistDamage);
		}

	}

	if (ImGui::CollapsingHeader("ロケットパンチ", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::DragFloat("下げる時間", &kRocketPunchLowerTime, 0.01f);
		ImGui::DragFloat("溜め時間", &kRocketPunchChargeTime, 0.01f);
		ImGui::DragFloat("突進時間", &kRocketPunchLaunchTime, 0.01f);
		ImGui::DragFloat("突進後の余韻時間", &kRocketPunchImpactWaitTime, 0.01f);
		ImGui::DragFloat("戻る前の待機時間", &kRocketPunchCooldownTime, 0.01f);
		ImGui::DragFloat("構え位置の外側オフセット", &kRocketPunchBossOffset, 0.1f);
		ImGui::DragFloat("突進距離", &kRocketPunchTravelDistance, 0.1f);
		ImGui::DragFloat("予測範囲の幅", &kRocketPunchTelegraphWidth, 0.1f);
		ImGui::DragFloat("溜めの振動幅", &kRocketPunchChargeShake, 0.01f);
		const bool isTelegraphColorChanged = ImGui::ColorEdit3("予測線の色", &kRocketPunchTelegraphColor.x) | ImGui::DragFloat("予測線の透明度", &kRocketPunchTelegraphAlpha, 0.01f);
		if (isTelegraphColorChanged) {
			GetGlobalVariables()->SetValue(className, "kRocketPunchTelegraphColor", kRocketPunchTelegraphColor);
			GetGlobalVariables()->SetValue(className, "kRocketPunchTelegraphAlpha", kRocketPunchTelegraphAlpha);
		}

	}

	if (ImGui::CollapsingHeader("追加攻撃パターン", ImGuiTreeNodeFlags_DefaultOpen)) {
		bool changed = false;
		changed |= ImGui::DragFloat("共通予兆時間", &kPatternPrepareTime, 0.01f);
		changed |= ImGui::DragFloat("共通攻撃時間", &kPatternAttackTime, 0.01f);
		changed |= ImGui::DragFloat("共通余韻時間", &kPatternWaitTime, 0.01f);
		changed |= ImGui::DragFloat("挟み込み開始距離", &kPincerDistance, 0.1f);
		changed |= ImGui::DragFloat("両手周回半径", &kOrbitHandRadius, 0.1f);
		changed |= ImGui::DragFloat("両手周回時間", &kOrbitHandTime, 0.01f);
		changed |= ImGui::DragFloat("追跡と退路封鎖時間", &kChaseTime, 0.01f);
		changed |= ImGui::DragInt("交互たたきつけ回数", &kAlternatingSlamCount, 1.0f);
		changed |= ImGui::DragInt("連続ロケットパンチ回数", &kDoubleRocketCount, 1.0f);
		changed |= ImGui::DragFloat("3連衝撃波の間隔", &kTripleShockWaveInterval, 0.01f);
		if (changed) {
			kAlternatingSlamCount = (std::max)(1, kAlternatingSlamCount);
			kDoubleRocketCount = (std::max)(1, kDoubleRocketCount);
			GetGlobalVariables()->SetValue(className, "kPatternPrepareTime", kPatternPrepareTime);
			GetGlobalVariables()->SetValue(className, "kPatternAttackTime", kPatternAttackTime);
			GetGlobalVariables()->SetValue(className, "kPatternWaitTime", kPatternWaitTime);
			GetGlobalVariables()->SetValue(className, "kPincerDistance", kPincerDistance);
			GetGlobalVariables()->SetValue(className, "kOrbitHandRadius", kOrbitHandRadius);
			GetGlobalVariables()->SetValue(className, "kOrbitHandTime", kOrbitHandTime);
			GetGlobalVariables()->SetValue(className, "kChaseTime", kChaseTime);
			GetGlobalVariables()->SetValue(className, "kAlternatingSlamCount", kAlternatingSlamCount);
			GetGlobalVariables()->SetValue(className, "kDoubleRocketCount", kDoubleRocketCount);
			GetGlobalVariables()->SetValue(className, "kTripleShockWaveInterval", kTripleShockWaveInterval);
		}

	}

	if (ImGui::CollapsingHeader("打ち返せるコマ射出", ImGuiTreeNodeFlags_DefaultOpen)) {
		const bool changed =
			ImGui::DragFloat("射出前の予兆時間", &kKomaShotPrepareTime, 0.01f) |
			ImGui::DragFloat("射出速度", &kKomaShotSpeed, 0.1f) |
			ImGui::DragFloat("打ち返した速度", &kKomaReflectSpeed, 0.1f) |
			ImGui::DragFloat("ボス方向へ補正する角度", &kKomaReflectCorrectionAngle, 0.5f) |
			ImGui::DragFloat("コマ衝突時の分岐角度", &kKomaCollisionSplitAngle, 0.5f) |
			ImGui::DragFloat("予測線の幅", &kKomaShotTelegraphWidth, 0.1f) |
			ImGui::DragFloat("点滅開始速度", &kKomaShotBlinkStartSpeed, 0.1f) |
			ImGui::DragFloat("射出直前の点滅速度", &kKomaShotBlinkEndSpeed, 0.1f);
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kKomaShotPrepareTime", kKomaShotPrepareTime);
			GetGlobalVariables()->SetValue(className, "kKomaShotSpeed", kKomaShotSpeed);
			GetGlobalVariables()->SetValue(className, "kKomaReflectSpeed", kKomaReflectSpeed);
			GetGlobalVariables()->SetValue(className, "kKomaReflectCorrectionAngle", kKomaReflectCorrectionAngle);
			GetGlobalVariables()->SetValue(className, "kKomaCollisionSplitAngle", kKomaCollisionSplitAngle);
			GetGlobalVariables()->SetValue(className, "kKomaShotTelegraphWidth", kKomaShotTelegraphWidth);
			GetGlobalVariables()->SetValue(className, "kKomaShotBlinkStartSpeed", kKomaShotBlinkStartSpeed);
			GetGlobalVariables()->SetValue(className, "kKomaShotBlinkEndSpeed", kKomaShotBlinkEndSpeed);
		}

	}

	if (ImGui::CollapsingHeader("地面衝撃波", ImGuiTreeNodeFlags_DefaultOpen)) {
		ShockWave::ImGuiSetting();
	}

	ImGui::End();
#endif
}

void Boss::SetStackTransforms() {
	// 通常コマのOBJは中心原点なので、最下段の底面が groundY (= worldTransform_.translate.y) に触れるように置く。
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		komaTransforms_[i] = Transform::Identity();
		komaTransforms_[i].translate = worldTransform_.translate;
		komaTransforms_[i].translate.y += kKomaHalfHeight + kKomaHeight * static_cast<float>(i);
	}

	// 頭コマは下端位置が通常コマと揃うように作られている。
	// そのため最上段コマの上面に、頭コマの下端をぴったり置く。
	headTransform_ = Transform::Identity();
	headTransform_.translate = worldTransform_.translate;
	headTransform_.translate.y += kKomaHeight * static_cast<float>(activeKomaCount_) + kHeadBottomFromOrigin;
}

// ============================================================
// コマCollider
// ============================================================

std::array<Collider*, 10> Boss::GetKomaColliders() {
	std::array<Collider*, kMaxKomaCount> colliders{};
	for (size_t i = 0; i < kMaxKomaCount; ++i) {
		colliders[i] = &komaColliders_[i];
	}

	return colliders;
}

std::array<Collider*, 2> Boss::GetFistColliders() {
	std::array<Collider*, kHandCount> colliders{};
	for (size_t i = 0; i < kHandCount; ++i) {
		colliders[i] = &hands_[i].collider;
	}

	return colliders;
}

std::array<Collider*, 2> Boss::GetHandBodyColliders() {
	std::array<Collider*, kHandCount> colliders{};
	for (size_t i = 0; i < kHandCount; ++i) {
		colliders[i] = &hands_[i].bodyCollider;
	}

	return colliders;
}

// ============================================================
// ロックオン候補
// ============================================================

std::array<LockOnTarget, 2> Boss::GetLockOnTargets() const {
	const size_t lowestKomaIndex = GetLowestStackedKomaIndex();
	const Transform* lowestKomaTransform = lowestKomaIndex < activeKomaCount_ ? &komaTransforms_[lowestKomaIndex] : nullptr;
	return { LockOnTarget{ lowestKomaTransform, kKomaLockOnRadius }, LockOnTarget{ &headTransform_, kHeadLockOnRadius } };
}
