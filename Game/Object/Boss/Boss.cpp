#include "Boss.h"
#include "Game/Object/ShockWave/ShockWave.h"
#include "Game/Initialize/InitializeGame.h"
#include "Engine/Utility/Easing/Easing.h"
#include <algorithm>
#include <cmath>
#include <numbers>

using namespace NemoEngine;

void Boss::Initialize(const std::map<std::string, Model*>& models) {
	spawnKomaSe_ = &LoadGameSound("resources/Sounds/BossSpawnKoma.mp3");
	hitKomaSe_ = &LoadGameSound("resources/Sounds/HitKoma.mp3");
	hitHeadSe_ = &LoadGameSound("resources/Sounds/HitBossHead.mp3");
	slamSe_ = &LoadGameSound("resources/Sounds/BossSlam.mp3");
	rocketPunchSe_ = &LoadGameSound("resources/Sounds/BossRocketPunch.mp3");
	komaShotSe_ = &LoadGameSound("resources/Sounds/BossKomaShot.mp3");
	lastAttackSe_ = &LoadGameSound("resources/Sounds/BossLastAttack.mp3");
	models_[kKomaModelName] = models.at(kKomaModelName);
	models_[kKomaHeadModelName] = models.at(kKomaHeadModelName);
	sadHeadTexture_ = TextureLoad("resources/Models/Boss/BossSadHead.png");
	damageHeadTexture_ = TextureLoad("resources/Models/Boss/BossDamageHead.png");
	normalHeadTextures_.clear();
	for (const SubMesh& subMesh : models_.at(kKomaHeadModelName)->subMeshes_) {
		normalHeadTextures_.push_back(subMesh.texture);
	}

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

	hands_.Initialize(this, models.at(kRightHandModelName), models.at(kLeftHandModelName), kFistRadius);
	hands_.ResetToHome(displayTransform_, headTransform_, kHandMinimumHomeHeight, kHandHeadHeightOffsetAtThreeKoma);

	fistTargetMarkerSprite_.texture_ = TextureLoad("resources/Textures/Lockon.png");
	fistTargetMarkerSprite_.material_.psoName = "Transparent";
	fistTargetMarkerSprite_.material_.color = { 1.0f, 0.2f, 0.2f, 0.85f };
	rocketPunchTelegraphSprite_.texture_ = GetWhiteTexture1x1();
	rocketPunchTelegraphSprite_.material_.psoName = "RocketPunchTelegraph";
	rocketPunchTelegraphSprite_.material_.color = { kRocketPunchTelegraphColor.x, kRocketPunchTelegraphColor.y, kRocketPunchTelegraphColor.z, kRocketPunchTelegraphAlpha };
	rocketPunchTelegraphSprite_.material_.enableLighting = false;
	// BTは攻撃単位を選択し、攻撃中の各フェーズはBoss側で継続して更新する。
	behaviorTree_.RegisterAction("BallSlam", [this]() { return UpdateBehaviorAction(0); });
	behaviorTree_.RegisterAction("RocketPunch", [this]() { return UpdateBehaviorAction(1); });
	behaviorTree_.RegisterAction("AlternatingSlam", [this]() { return UpdateBehaviorAction(2); });
	behaviorTree_.RegisterAction("DoubleRocketPunch", [this]() { return UpdateBehaviorAction(3); });
	behaviorTree_.RegisterAction("Pincer", [this]() { return UpdateBehaviorAction(4); });
	behaviorTree_.RegisterAction("TripleShockWave", [this]() { return UpdateBehaviorAction(5); });
	behaviorTree_.RegisterAction("OrbitHands", [this]() { return UpdateBehaviorAction(6); });
	behaviorTree_.RegisterAction("KomaShot", [this]() { return UpdateBehaviorAction(7); });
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
		// 攻撃判定は止めたまま、既に飛んでいるコマとボスの動きは継続する。
		UpdateKomaStates();
		UpdateMovement();
		UpdateFacingPlayer();
		UpdateHandFormation();
		UpdateHandReturn();
		UpdateFistColliders();
		return;
	}

	for (size_t i = 0; i < kHandCount; ++i) {
		BossHands::Hand& hand = hands_.GetHand(i);
		// 討伐後に落ちた手も、攻撃ではなく障害物として残す。
		const bool isFinalHandFall = hand.isFalling || hand.isFallen;
		const bool isAttackingHand = scriptedAttackType_ != ScriptedAttackType::kNone || (i == attackingHandIndex_ && (fistAttackPhase_ != FistAttackPhase::kInactive || rocketPunchPhase_ != RocketPunchPhase::kInactive));
		hand.bodyCollider.SetEnabled(isActive_ && hands_.IsVisible() && !hand.isEntering && !isAttackingHand && (finalDefeatPhase_ == FinalDefeatPhase::kNone || isFinalHandFall));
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
		const bool isDebugActionWaiting = debugQueuedAction_ >= 0;
		const bool isForcedActionWaiting = forcedQueuedAction_ >= 0;
		if (!isAttackRunning && phaseTransitionSafetyTimer_ > 0.0f) {
			phaseTransitionSafetyTimer_ = (std::max)(0.0f, phaseTransitionSafetyTimer_ - GetDeltaTime());
		} else if (!isAttackRunning && attackIntervalTimer_ > 0.0f && !isDebugActionWaiting && !isForcedActionWaiting) {
			attackIntervalTimer_ = (std::max)(0.0f, attackIntervalTimer_ - GetDeltaTime());
		} else {
			const bool shouldRunDebugAction = debugRunningAction_ >= 0 || (!isAttackRunning && isDebugActionWaiting);
			if (shouldRunDebugAction) {
				UpdateDebugAction();
			} else if (forcedRunningAction_ >= 0 || (!isAttackRunning && isForcedActionWaiting)) {
				UpdateForcedAction();
			} else {
				behaviorTree_.Tick();
			}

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

	for (size_t i = 0; i < kHandCount; ++i) {
		BossHands::Hand& hand = hands_.GetHand(i);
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

	const Vector3 playerPosition = playerTransform_->translate;
	const Vector3 delta = movement_.Update(worldTransform_.translate, &playerPosition, arenaCenter_, arenaRadius_, kKomaRadius, phaseIndex_, GetDeltaTime());
	MoveBoss(delta);

}

void Boss::StartGameOverBehavior() {
	if (isGameOverBehaviorActive_) {
		return;
	}

	//=============ゲームオーバー時の戦闘終了=============
	isGameOverBehaviorActive_ = true;
	hands_.CancelEntrance();
	isBattleStartWaiting_ = false;
	isInitialBattleSequenceActive_ = false;
	isShockWaveRequested_ = false;
	StopFistAttack();
	for (size_t i = 0; i < kHandCount; ++i) {
		BossHands::Hand& hand = hands_.GetHand(i);
		hand.isEntering = false;
		hand.attackCollider.SetEnabled(false);
		hand.bodyCollider.SetEnabled(false);
	}

	StartHandReturn();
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
	const Vector3* playerPosition = playerTransform_ ? &playerTransform_->translate : nullptr;
	movement_.Reset(worldTransform_.translate, playerPosition, arenaCenter_);
}

void Boss::DrawMovementBoundary() const {
	movement_.DrawBoundary(arenaCenter_, arenaRadius_, kKomaRadius);
}

// ============================================================
// 調整値の登録と適用
// ============================================================

void Boss::RegisterGlobalVariables() {
	GetGlobalVariables()->CreatGroup(className);
	GetGlobalVariables()->AddItem(className, "kKomaLaunchSpeed", kKomaLaunchSpeed);
	GetGlobalVariables()->AddItem(className, "kKomaSupportReleaseDistance", kKomaSupportReleaseDistance);
	GetGlobalVariables()->AddItem(className, "kAttackInterval", kAttackInterval);
	GetGlobalVariables()->AddItem(className, "kPhaseTransitionSafetyTime", kPhaseTransitionSafetyTime);
	BossMovement::RegisterGlobalVariables(className);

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
	GetGlobalVariables()->AddItem(className, "kPhase3HandReturnSpeedMultiplier", kPhase3HandReturnSpeedMultiplier);
	GetGlobalVariables()->AddItem(className, "kPhase3AttackWaitTimeMultiplier", kPhase3AttackWaitTimeMultiplier);
	GetGlobalVariables()->AddItem(className, "kHandRotationSpeed", kHandRotationSpeed);
	GetGlobalVariables()->AddItem(className, "kHandIdleYawOffset", kHandIdleYawOffset);
	GetGlobalVariables()->AddItem(className, "kHandEntranceTime", kHandEntranceTime);
	GetGlobalVariables()->AddItem(className, "kHandEntranceDistance", kHandEntranceDistance);
	GetGlobalVariables()->AddItem(className, "kHandEntranceHeight", kHandEntranceHeight);
	GetGlobalVariables()->AddItem(className, "kRocketPunchLowerTime", kRocketPunchLowerTime);
	GetGlobalVariables()->AddItem(className, "kRocketPunchChargeTime", kRocketPunchChargeTime);
	GetGlobalVariables()->AddItem(className, "kRocketPunchLaunchTime", kRocketPunchLaunchTime);
	GetGlobalVariables()->AddItem(className, "kRocketPunchImpactWaitTime", kRocketPunchImpactWaitTime);
	GetGlobalVariables()->AddItem(className, "kRocketPunchCooldownTime", kRocketPunchCooldownTime);
	GetGlobalVariables()->AddItem(className, "kRocketPunchBossOffset", kRocketPunchBossOffset);
	GetGlobalVariables()->AddItem(className, "kRocketPunchTravelDistance", kRocketPunchTravelDistance);
	GetGlobalVariables()->AddItem(className, "kRocketPunchChargeShake", kRocketPunchChargeShake);
	GetGlobalVariables()->AddItem(className, "kRocketPunchTelegraphWidth", kRocketPunchTelegraphWidth);
	GetGlobalVariables()->AddItem(className, "kRocketPunchTelegraphColor", kRocketPunchTelegraphColor);
	GetGlobalVariables()->AddItem(className, "kRocketPunchTelegraphAlpha", kRocketPunchTelegraphAlpha);
	GetGlobalVariables()->AddItem(className, "kPatternPrepareTime", kPatternPrepareTime);
	GetGlobalVariables()->AddItem(className, "kPatternAttackTime", kPatternAttackTime);
	GetGlobalVariables()->AddItem(className, "kPatternWaitTime", kPatternWaitTime);
	GetGlobalVariables()->AddItem(className, "kPincerDistance", kPincerDistance);
	GetGlobalVariables()->AddItem(className, "kPincerHeight", kPincerHeight);
	GetGlobalVariables()->AddItem(className, "kPincerHoldTime", kPincerHoldTime);
	GetGlobalVariables()->AddItem(className, "kOrbitHandRadius", kOrbitHandRadius);
	GetGlobalVariables()->AddItem(className, "kOrbitTelegraphRadius", kOrbitTelegraphRadius);
	GetGlobalVariables()->AddItem(className, "kOrbitHandLowerTime", kOrbitHandLowerTime);
	GetGlobalVariables()->AddItem(className, "kOrbitHandWarningTime", kOrbitHandWarningTime);
	GetGlobalVariables()->AddItem(className, "kOrbitHandTime", kOrbitHandTime);
	GetGlobalVariables()->AddItem(className, "kOrbitHandRevolutions", kOrbitHandRevolutions);
	GetGlobalVariables()->AddItem(className, "kAlternatingSlamCount", kAlternatingSlamCount);
	GetGlobalVariables()->AddItem(className, "kDoubleRocketCount", kDoubleRocketCount);
	GetGlobalVariables()->AddItem(className, "kTripleShockWaveInterval", kTripleShockWaveInterval);
	GetGlobalVariables()->AddItem(className, "kTripleShockWaveHandHopHeight", kTripleShockWaveHandHopHeight);
	GetGlobalVariables()->AddItem(className, "kTripleShockWaveRaiseRatio", kTripleShockWaveRaiseRatio);
	GetGlobalVariables()->AddItem(className, "kKomaShotPrepareTime", kKomaShotPrepareTime);
	GetGlobalVariables()->AddItem(className, "kKomaShotSpeed", kKomaShotSpeed);
	GetGlobalVariables()->AddItem(className, "kKomaShotPlayerKnockbackSpeed", kKomaShotPlayerKnockbackSpeed);
	GetGlobalVariables()->AddItem(className, "kKomaReflectSpeed", kKomaReflectSpeed);
	GetGlobalVariables()->AddItem(className, "kKomaReflectCorrectionAngle", kKomaReflectCorrectionAngle);
	GetGlobalVariables()->AddItem(className, "kKomaCollisionSplitAngle", kKomaCollisionSplitAngle);
	GetGlobalVariables()->AddItem(className, "kKomaShotTelegraphWidth", kKomaShotTelegraphWidth);
	GetGlobalVariables()->AddItem(className, "kKomaShotTrackingRatio", kKomaShotTrackingRatio);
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
	GetGlobalVariables()->AddItem(className, "kSpawnKomaSeVolume", kSpawnKomaSeVolume);
	GetGlobalVariables()->AddItem(className, "kHitKomaSeVolume", kHitKomaSeVolume);
	GetGlobalVariables()->AddItem(className, "kHitHeadSeVolume", kHitHeadSeVolume);
	GetGlobalVariables()->AddItem(className, "kSlamSeVolume", kSlamSeVolume);
	GetGlobalVariables()->AddItem(className, "kRocketPunchSeVolume", kRocketPunchSeVolume);
	GetGlobalVariables()->AddItem(className, "kKomaShotSeVolume", kKomaShotSeVolume);
	GetGlobalVariables()->AddItem(className, "kLastAttackSeVolume", kLastAttackSeVolume);
}

void Boss::ApplyGlobalVariables() {
	kKomaLaunchSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaLaunchSpeed");
	kKomaSupportReleaseDistance = GetGlobalVariables()->GetValue<float>(className, "kKomaSupportReleaseDistance");
	kAttackInterval = GetGlobalVariables()->GetValue<float>(className, "kAttackInterval");
	kPhaseTransitionSafetyTime = GetGlobalVariables()->GetValue<float>(className, "kPhaseTransitionSafetyTime");
	BossMovement::ApplyGlobalVariables(className);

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
	kPhase3HandReturnSpeedMultiplier = GetGlobalVariables()->GetValue<float>(className, "kPhase3HandReturnSpeedMultiplier");
	kPhase3AttackWaitTimeMultiplier = GetGlobalVariables()->GetValue<float>(className, "kPhase3AttackWaitTimeMultiplier");
	kHandRotationSpeed = GetGlobalVariables()->GetValue<float>(className, "kHandRotationSpeed");
	kHandIdleYawOffset = GetGlobalVariables()->GetValue<float>(className, "kHandIdleYawOffset");
	kHandEntranceTime = GetGlobalVariables()->GetValue<float>(className, "kHandEntranceTime");
	kHandEntranceDistance = GetGlobalVariables()->GetValue<float>(className, "kHandEntranceDistance");
	kHandEntranceHeight = GetGlobalVariables()->GetValue<float>(className, "kHandEntranceHeight");
	kRocketPunchLowerTime = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchLowerTime");
	kRocketPunchChargeTime = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchChargeTime");
	kRocketPunchLaunchTime = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchLaunchTime");
	kRocketPunchImpactWaitTime = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchImpactWaitTime");
	kRocketPunchCooldownTime = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchCooldownTime");
	kRocketPunchBossOffset = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchBossOffset");
	kRocketPunchTravelDistance = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchTravelDistance");
	kRocketPunchChargeShake = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchChargeShake");
	kRocketPunchTelegraphWidth = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchTelegraphWidth");
	kRocketPunchTelegraphColor = GetGlobalVariables()->GetValue<Vector3>(className, "kRocketPunchTelegraphColor");
	kRocketPunchTelegraphAlpha = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchTelegraphAlpha");
	kPatternPrepareTime = GetGlobalVariables()->GetValue<float>(className, "kPatternPrepareTime");
	kPatternAttackTime = GetGlobalVariables()->GetValue<float>(className, "kPatternAttackTime");
	kPatternWaitTime = GetGlobalVariables()->GetValue<float>(className, "kPatternWaitTime");
	kPincerDistance = GetGlobalVariables()->GetValue<float>(className, "kPincerDistance");
	kPincerHeight = GetGlobalVariables()->GetValue<float>(className, "kPincerHeight");
	kPincerHoldTime = GetGlobalVariables()->GetValue<float>(className, "kPincerHoldTime");
	kOrbitHandRadius = GetGlobalVariables()->GetValue<float>(className, "kOrbitHandRadius");
	kOrbitTelegraphRadius = GetGlobalVariables()->GetValue<float>(className, "kOrbitTelegraphRadius");
	kOrbitHandLowerTime = GetGlobalVariables()->GetValue<float>(className, "kOrbitHandLowerTime");
	kOrbitHandWarningTime = GetGlobalVariables()->GetValue<float>(className, "kOrbitHandWarningTime");
	kOrbitHandTime = GetGlobalVariables()->GetValue<float>(className, "kOrbitHandTime");
	kOrbitHandRevolutions = (std::max)(1, GetGlobalVariables()->GetValue<int32_t>(className, "kOrbitHandRevolutions"));
	kAlternatingSlamCount = GetGlobalVariables()->GetValue<int32_t>(className, "kAlternatingSlamCount");
	kDoubleRocketCount = GetGlobalVariables()->GetValue<int32_t>(className, "kDoubleRocketCount");
	kTripleShockWaveInterval = GetGlobalVariables()->GetValue<float>(className, "kTripleShockWaveInterval");
	kTripleShockWaveHandHopHeight = GetGlobalVariables()->GetValue<float>(className, "kTripleShockWaveHandHopHeight");
	kTripleShockWaveRaiseRatio = GetGlobalVariables()->GetValue<float>(className, "kTripleShockWaveRaiseRatio");
	kKomaShotPrepareTime = GetGlobalVariables()->GetValue<float>(className, "kKomaShotPrepareTime");
	kKomaShotSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaShotSpeed");
	kKomaShotPlayerKnockbackSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaShotPlayerKnockbackSpeed");
	kKomaReflectSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaReflectSpeed");
	kKomaReflectCorrectionAngle = GetGlobalVariables()->GetValue<float>(className, "kKomaReflectCorrectionAngle");
	kKomaCollisionSplitAngle = GetGlobalVariables()->GetValue<float>(className, "kKomaCollisionSplitAngle");
	kKomaShotTelegraphWidth = GetGlobalVariables()->GetValue<float>(className, "kKomaShotTelegraphWidth");
	kKomaShotTrackingRatio = GetGlobalVariables()->GetValue<float>(className, "kKomaShotTrackingRatio");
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
	kSpawnKomaSeVolume = GetGlobalVariables()->GetValue<float>(className, "kSpawnKomaSeVolume");
	kHitKomaSeVolume = GetGlobalVariables()->GetValue<float>(className, "kHitKomaSeVolume");
	kHitHeadSeVolume = GetGlobalVariables()->GetValue<float>(className, "kHitHeadSeVolume");
	kSlamSeVolume = GetGlobalVariables()->GetValue<float>(className, "kSlamSeVolume");
	kRocketPunchSeVolume = GetGlobalVariables()->GetValue<float>(className, "kRocketPunchSeVolume");
	kKomaShotSeVolume = GetGlobalVariables()->GetValue<float>(className, "kKomaShotSeVolume");
	kLastAttackSeVolume = GetGlobalVariables()->GetValue<float>(className, "kLastAttackSeVolume");
}

void Boss::Draw() {
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		if (isKomaVisible_[i]) {
			// 飛行中はワールド座標で描画する。見た目用のボス回転を掛けると、飛ぶ軌道まで回転してしまう。
			const Transform drawTransform = komaStates_[i] == KomaState::kLaunched ? komaTransforms_[i] : MakeDisplayTransform(komaTransforms_[i]);
			DrawModel(*models_.at(kKomaModelName), drawTransform);
		}

	}

	if (!isDefeatHeadHidden_) {
		Model& headModel = *models_.at(kKomaHeadModelName);
		const bool isFinalDamageFace = finalDefeatPhase_ == FinalDefeatPhase::kBalance || finalDefeatPhase_ == FinalDefeatPhase::kFinalLaunch;
		const bool isSadFace = headHitReactionPhase_ == HeadHitReactionPhase::kKnockback ||
			headHitReactionPhase_ == HeadHitReactionPhase::kStun || finalDefeatPhase_ == FinalDefeatPhase::kStaggerLaunch;
		for (size_t i = 0; i < headModel.subMeshes_.size(); ++i) {
			if (isFinalDamageFace) {
				headModel.subMeshes_[i].texture = damageHeadTexture_;
			} else if (isSadFace) {
				headModel.subMeshes_[i].texture = sadHeadTexture_;
			} else if (i < normalHeadTextures_.size()) {
				headModel.subMeshes_[i].texture = normalHeadTextures_[i];
			}

		}

		DrawModel(headModel, MakeDisplayTransform(headTransform_));
	}

	hands_.Draw(isActive_);

	DrawMovementBoundary();
	DrawFistTargetMarker();
	DrawRocketPunchTelegraph();
}

// ============================================================
// 表示用Transform
// ============================================================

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

void Boss::SetDebugPhase(int32_t phaseIndex) {
	phaseIndex_ = std::clamp(phaseIndex, 0, kMaxHealth - 1);
	health_ = kMaxHealth - phaseIndex_;
	activeKomaCount_ = kPhaseKomaCounts[phaseIndex_];
	nextKomaCount_ = activeKomaCount_;
	debugSelectedPhase_ = phaseIndex_;

	// 攻撃や演出の途中状態を残さず、選択した形態の通常戦闘状態へ組み直す。
	StopFistAttack();
	isAwakened_ = true;
	isActive_ = true;
	isDefeated_ = false;
	isDefeatRequested_ = false;
	isGameOverBehaviorActive_ = false;
	isBattleStartWaiting_ = false;
	isInitialBattleSequenceActive_ = false;
	hasIntroHandsStarted_ = false;
	finalDefeatPhase_ = FinalDefeatPhase::kNone;
	isDefeatHeadHidden_ = false;
	hasDefeatStarEmitted_ = false;
	isDefeatStarRequested_ = false;
	headHitReactionPhase_ = HeadHitReactionPhase::kInactive;
	isHeadFalling_ = false;
	pendingStackFallLaunchIndex_ = kMaxKomaCount;
	SetStackedState();
	phaseTransitionSafetyTimer_ = kPhaseTransitionSafetyTime;
	actionsSinceKomaShot_ = 0;
	forcedQueuedAction_ = phaseIndex_ == 2 ? kPincerActionIndex : phaseIndex_ == 3 ? kTripleShockWaveActionIndex : -1;
	hands_.ResetToHome(displayTransform_, headTransform_, kHandMinimumHomeHeight, kHandHeadHeightOffsetAtThreeKoma);
	hands_.SetVisible(true);
}

void Boss::ImGuiSetting() {
#ifdef USE_IMGUI
	ImGui::Begin("Boss Setting");
	ImGui::Checkbox("ボスを有効化", &isActive_);
	ImGui::Text("HP: %d / %d", health_, kMaxHealth);
	ImGui::Text("現在のコマ数: %zu", activeKomaCount_);
	if (ImGui::CollapsingHeader("形態変更デバッグ", ImGuiTreeNodeFlags_DefaultOpen)) {
		const char* phaseNames[] = {
			"第一形態  HP4 / 3段",
			"第二形態  HP3 / 5段",
			"第三形態  HP2 / 7段",
			"第四形態  HP1 / 10段",
		};
		ImGui::Combo("変更先", &debugSelectedPhase_, phaseNames, IM_ARRAYSIZE(phaseNames));
		if (ImGui::Button("選択した形態へ変更")) {
			SetDebugPhase(debugSelectedPhase_);
		}

	}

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
		hands_.ResetToHome(displayTransform_, headTransform_, kHandMinimumHomeHeight, kHandHeadHeightOffsetAtThreeKoma);
		hands_.SetVisible(true);
		SetStackedState();
		isActive_ = true;
	}

	if (ImGui::CollapsingHeader("通常移動", ImGuiTreeNodeFlags_DefaultOpen)) {
		movement_.ImGuiSetting(className, phaseIndex_);
		if (ImGui::DragFloat("攻撃までの移動時間", &kAttackInterval, 0.1f)) {
			GetGlobalVariables()->SetValue(className, "kAttackInterval", kAttackInterval);
		}

		if (ImGui::DragFloat("形態移行後の安全時間", &kPhaseTransitionSafetyTime, 0.01f)) {
			GetGlobalVariables()->SetValue(className, "kPhaseTransitionSafetyTime", kPhaseTransitionSafetyTime);
		}

	}

	if (ImGui::CollapsingHeader("サウンド", ImGuiTreeNodeFlags_DefaultOpen)) {
		bool changed = ImGui::DragFloat("コマ出現", &kSpawnKomaSeVolume, 0.01f);
		changed = ImGui::DragFloat("コマ命中", &kHitKomaSeVolume, 0.01f) || changed;
		changed = ImGui::DragFloat("頭への命中", &kHitHeadSeVolume, 0.01f) || changed;
		changed = ImGui::DragFloat("たたきつけ", &kSlamSeVolume, 0.01f) || changed;
		changed = ImGui::DragFloat("ロケットパンチ", &kRocketPunchSeVolume, 0.01f) || changed;
		changed = ImGui::DragFloat("コマ射出", &kKomaShotSeVolume, 0.01f) || changed;
		changed = ImGui::DragFloat("最後の追撃", &kLastAttackSeVolume, 0.01f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kSpawnKomaSeVolume", kSpawnKomaSeVolume);
			GetGlobalVariables()->SetValue(className, "kHitKomaSeVolume", kHitKomaSeVolume);
			GetGlobalVariables()->SetValue(className, "kHitHeadSeVolume", kHitHeadSeVolume);
			GetGlobalVariables()->SetValue(className, "kSlamSeVolume", kSlamSeVolume);
			GetGlobalVariables()->SetValue(className, "kRocketPunchSeVolume", kRocketPunchSeVolume);
			GetGlobalVariables()->SetValue(className, "kKomaShotSeVolume", kKomaShotSeVolume);
			GetGlobalVariables()->SetValue(className, "kLastAttackSeVolume", kLastAttackSeVolume);
		}

	}

	if (ImGui::CollapsingHeader("第三形態以降の高速化", ImGuiTreeNodeFlags_DefaultOpen)) {
		bool changed = ImGui::DragFloat("手の帰還速度倍率", &kPhase3HandReturnSpeedMultiplier, 0.01f);
		changed = ImGui::DragFloat("攻撃後の待機時間倍率", &kPhase3AttackWaitTimeMultiplier, 0.01f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kPhase3HandReturnSpeedMultiplier", kPhase3HandReturnSpeedMultiplier);
			GetGlobalVariables()->SetValue(className, "kPhase3AttackWaitTimeMultiplier", kPhase3AttackWaitTimeMultiplier);
		}

	}

	if (ImGui::CollapsingHeader("BTデバッグ")) {
		if (ImGui::Button("BT監視モードを開く")) {
			RegisterBehaviorTree("Boss", kBehaviorTreeFilePath);
			BehaviorTreeDebugModeStart("Boss", &behaviorTree_);
		}

	}

	if (ImGui::CollapsingHeader("行動指定デバッグ", ImGuiTreeNodeFlags_DefaultOpen)) {
		const char* actionNames[] = {
			"拳たたきつけ",
			"ロケットパンチ",
			"交互たたきつけ",
			"連続ロケットパンチ",
			"挟み込み",
			"3連衝撃波",
			"両手周回",
			"コマ射出",
		};
		ImGui::Combo("次に出す行動", &debugSelectedAction_, actionNames, IM_ARRAYSIZE(actionNames));
		if (ImGui::Button("次の行動として予約")) {
			debugQueuedAction_ = debugSelectedAction_;
		}

		ImGui::SameLine();
		if (ImGui::Button("予約を取り消す")) {
			debugQueuedAction_ = -1;
		}

		if (debugRunningAction_ >= 0) {
			ImGui::Text("実行中: %s", actionNames[debugRunningAction_]);
		} else if (debugQueuedAction_ >= 0) {
			ImGui::Text("次の行動: %s", actionNames[debugQueuedAction_]);
		} else {
			ImGui::Text("予約なし");
		}

		ImGui::TextDisabled("コマ射出は残り3段以上の時だけ実行できます");
		ImGui::Text("コマ射出後の完了行動数: %d / %d", actionsSinceKomaShot_, kActionsBeforeForcedKomaShot);
		if (forcedRunningAction_ >= 0) {
			ImGui::Text("固定行動を実行中: %s", actionNames[forcedRunningAction_]);
		} else if (forcedQueuedAction_ >= 0) {
			ImGui::Text("次の固定行動: %s", actionNames[forcedQueuedAction_]);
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
		bool changed = ImGui::DragFloat("のけぞり時間", &kHeadHitKnockbackTime, 0.01f);
		changed = ImGui::DragFloat("痺れ時間", &kHeadHitStunTime, 0.01f) || changed;
		changed = ImGui::DragFloat("のけぞり距離", &kHeadHitKnockbackDistance, 0.01f) || changed;
		changed = ImGui::DragFloat("のけぞり角度", &kHeadHitTiltAngle, 0.01f) || changed;
		changed = ImGui::DragFloat("痺れの振動幅", &kHeadHitShakeAmplitude, 0.005f) || changed;
		changed = ImGui::DragFloat("痺れの振動速度", &kHeadHitShakeFrequency, 1.0f) || changed;
		changed = ImGui::DragFloat("叩きつけ時間", &kHeadSlamTime, 0.01f) || changed;
		changed = ImGui::DragFloat("姿勢を正した後の間", &kHeadSlamRecoveryTime, 0.01f) || changed;
		changed = ImGui::DragFloat("叩きつけの跳ね上がり", &kHeadSlamHopHeight, 0.01f) || changed;
		changed = ImGui::DragFloat("ノックバック範囲", &kHeadSlamKnockbackRadius, 0.1f) || changed;
		changed = ImGui::DragFloat("ノックバック速度", &kHeadSlamKnockbackSpeed, 0.1f) || changed;
		changed = ImGui::DragFloat("ノックバックの打ち上げ角度", &kHeadSlamKnockbackAngle, 0.01f) || changed;
		changed = ImGui::DragFloat("初回ジャンプ回転時間", &kIntroJumpSpinTime, 0.01f) || changed;
		changed = ImGui::DragFloat("初回ジャンプの高さ", &kIntroJumpHeight, 0.1f) || changed;
		changed = ImGui::DragFloat("ジャンプ中に手を呼ぶタイミング", &kIntroHandsStartTiming, 0.01f) || changed;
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

		bool changed = ImGui::DragFloat("端までの吹き飛び時間", &kFinalStaggerTime, 0.01f);
		changed = ImGui::DragFloat("端からの余白", &kFinalStaggerEdgeInset, 0.1f) || changed;
		changed = ImGui::DragFloat("ふらつき時の高さ", &kFinalBalanceHeightOffset, 0.01f) || changed;
		changed = ImGui::DragFloat("ふらつき幅", &kFinalBalanceAmplitude, 0.01f) || changed;
		changed = ImGui::DragFloat("ふらつき速度", &kFinalBalanceFrequency, 0.1f) || changed;
		changed = ImGui::DragFloat("ふらつき角度", &kFinalBalanceTiltAngle, 0.01f) || changed;
		changed = ImGui::DragFloat("追撃後の吹き飛び時間", &kFinalLaunchTime, 0.01f) || changed;
		changed = ImGui::DragFloat("追撃後の吹き飛び速度", &kFinalLaunchSpeed, 0.5f) || changed;
		changed = ImGui::DragFloat("キラーンを見る時間", &kFinalStarCameraHoldTime, 0.01f) || changed;
		changed = ImGui::DragFloat("キラーン後の余韻時間", &kFinalStarWaitTime, 0.01f) || changed;
		changed = ImGui::DragFloat("手の落下重力", &kHandFallGravity, 0.5f) || changed;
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
		bool changed = ImGui::DragFloat("拳の半径", &kFistRadius, 0.01f);
		changed = ImGui::DragFloat("持ち上げ高さ", &kFistRaiseHeight, 0.1f) || changed;
		changed = ImGui::DragFloat("持ち上げ時間", &kFistRaiseTime, 0.01f) || changed;
		changed = ImGui::DragFloat("位置固定後の予兆時間", &kFistLockOnTime, 0.01f) || changed;
		changed = ImGui::DragFloat("振り下ろし時間", &kFistSlamTime, 0.01f) || changed;
		changed = ImGui::DragFloat("叩きつけ後の余韻時間", &kFistImpactWaitTime, 0.01f) || changed;
		changed = ImGui::DragFloat("次の攻撃までの時間", &kFistCooldownTime, 0.01f) || changed;
		changed = ImGui::DragFloat("予兆の振動幅", &kFistShakeAmplitude, 0.01f) || changed;
		changed = ImGui::DragFloat("予兆の振動速度", &kFistShakeFrequency, 1.0f) || changed;
		changed = ImGui::DragFloat("被弾後の手の帰還速度", &kHandReturnSpeed, 0.1f) || changed;
		changed = ImGui::DragFloat("手の回転補間速度", &kHandRotationSpeed, 0.1f) || changed;
		changed = ImGui::DragFloat("待機時の左右角度", &kHandIdleYawOffset, 0.01f) || changed;
		changed = ImGui::DragFloat("初回登場時間", &kHandEntranceTime, 0.01f) || changed;
		changed = ImGui::DragFloat("初回登場距離", &kHandEntranceDistance, 0.1f) || changed;
		changed = ImGui::DragFloat("初回登場の高さ", &kHandEntranceHeight, 0.1f) || changed;
		changed = ImGui::DragFloat("予兆マーカーの大きさ", &kFistTargetMarkerScale, 0.1f) || changed;
		changed = ImGui::ColorEdit3("予兆マーカーの色", &kFistTargetMarkerColor.x) || changed;
		changed = ImGui::DragFloat("予兆マーカーの透明度", &kFistTargetMarkerAlpha, 0.01f) || changed;
		changed = ImGui::DragInt("拳のダメージ", &kFistDamage, 1.0f) || changed;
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
		bool changed = ImGui::DragFloat("構え位置へ移動する時間", &kRocketPunchLowerTime, 0.01f);
		changed = ImGui::DragFloat("狙い確定後の猶予時間", &kRocketPunchChargeTime, 0.01f) || changed;
		changed = ImGui::DragFloat("射出時間", &kRocketPunchLaunchTime, 0.01f) || changed;
		changed = ImGui::DragFloat("射出後の余韻時間", &kRocketPunchImpactWaitTime, 0.01f) || changed;
		changed = ImGui::DragFloat("帰還完了後の待機時間", &kRocketPunchCooldownTime, 0.01f) || changed;
		changed = ImGui::DragFloat("構え位置の外側オフセット", &kRocketPunchBossOffset, 0.1f) || changed;
		changed = ImGui::DragFloat("射出距離", &kRocketPunchTravelDistance, 0.1f) || changed;
		changed = ImGui::DragFloat("予測範囲の幅", &kRocketPunchTelegraphWidth, 0.1f) || changed;
		changed = ImGui::DragFloat("狙い確定中の振動幅", &kRocketPunchChargeShake, 0.01f) || changed;
		bool isTelegraphColorChanged = ImGui::ColorEdit3("予測線の色", &kRocketPunchTelegraphColor.x);
		isTelegraphColorChanged = ImGui::DragFloat("予測線の透明度", &kRocketPunchTelegraphAlpha, 0.01f) || isTelegraphColorChanged;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kRocketPunchLowerTime", kRocketPunchLowerTime);
			GetGlobalVariables()->SetValue(className, "kRocketPunchChargeTime", kRocketPunchChargeTime);
			GetGlobalVariables()->SetValue(className, "kRocketPunchLaunchTime", kRocketPunchLaunchTime);
			GetGlobalVariables()->SetValue(className, "kRocketPunchImpactWaitTime", kRocketPunchImpactWaitTime);
			GetGlobalVariables()->SetValue(className, "kRocketPunchCooldownTime", kRocketPunchCooldownTime);
			GetGlobalVariables()->SetValue(className, "kRocketPunchBossOffset", kRocketPunchBossOffset);
			GetGlobalVariables()->SetValue(className, "kRocketPunchTravelDistance", kRocketPunchTravelDistance);
			GetGlobalVariables()->SetValue(className, "kRocketPunchChargeShake", kRocketPunchChargeShake);
			GetGlobalVariables()->SetValue(className, "kRocketPunchTelegraphWidth", kRocketPunchTelegraphWidth);
		}

		if (isTelegraphColorChanged) {
			GetGlobalVariables()->SetValue(className, "kRocketPunchTelegraphColor", kRocketPunchTelegraphColor);
			GetGlobalVariables()->SetValue(className, "kRocketPunchTelegraphAlpha", kRocketPunchTelegraphAlpha);
		}

	}

	if (ImGui::CollapsingHeader("追加攻撃パターン", ImGuiTreeNodeFlags_DefaultOpen)) {
		bool changed = false;
		changed = ImGui::DragFloat("共通予兆時間", &kPatternPrepareTime, 0.01f) || changed;
		changed = ImGui::DragFloat("共通攻撃時間", &kPatternAttackTime, 0.01f) || changed;
		changed = ImGui::DragFloat("共通余韻時間", &kPatternWaitTime, 0.01f) || changed;
		changed = ImGui::DragFloat("挟み込み開始距離", &kPincerDistance, 0.1f) || changed;
		changed = ImGui::DragFloat("挟み込み待機位置の高さ", &kPincerHeight, 0.1f) || changed;
		changed = ImGui::DragFloat("挟み込み前の静止時間", &kPincerHoldTime, 0.01f) || changed;
		changed = ImGui::DragFloat("両手周回半径", &kOrbitHandRadius, 0.1f) || changed;
		changed = ImGui::DragFloat("周回予告半径", &kOrbitTelegraphRadius, 0.1f) || changed;
		changed = ImGui::DragFloat("両手を下ろす時間", &kOrbitHandLowerTime, 0.01f) || changed;
		changed = ImGui::DragFloat("周回開始前の予告時間", &kOrbitHandWarningTime, 0.01f) || changed;
		changed = ImGui::DragFloat("両手の周回時間", &kOrbitHandTime, 0.01f) || changed;
		changed = ImGui::DragInt("両手の周回数", &kOrbitHandRevolutions, 1.0f) || changed;
		changed = ImGui::DragInt("交互たたきつけ回数", &kAlternatingSlamCount, 1.0f) || changed;
		changed = ImGui::DragInt("連続ロケットパンチ回数", &kDoubleRocketCount, 1.0f) || changed;
		changed = ImGui::DragFloat("3連衝撃波の間隔", &kTripleShockWaveInterval, 0.01f) || changed;
		changed = ImGui::DragFloat("3連衝撃波の手の上下幅", &kTripleShockWaveHandHopHeight, 0.01f) || changed;
		changed = ImGui::DragFloat("3連衝撃波の上昇時間割合", &kTripleShockWaveRaiseRatio, 0.01f) || changed;
		if (changed) {
			kAlternatingSlamCount = (std::max)(1, kAlternatingSlamCount);
			kDoubleRocketCount = (std::max)(1, kDoubleRocketCount);
			kOrbitHandRevolutions = (std::max)(1, kOrbitHandRevolutions);
			GetGlobalVariables()->SetValue(className, "kPatternPrepareTime", kPatternPrepareTime);
			GetGlobalVariables()->SetValue(className, "kPatternAttackTime", kPatternAttackTime);
			GetGlobalVariables()->SetValue(className, "kPatternWaitTime", kPatternWaitTime);
			GetGlobalVariables()->SetValue(className, "kPincerDistance", kPincerDistance);
			GetGlobalVariables()->SetValue(className, "kPincerHeight", kPincerHeight);
			GetGlobalVariables()->SetValue(className, "kPincerHoldTime", kPincerHoldTime);
			GetGlobalVariables()->SetValue(className, "kOrbitHandRadius", kOrbitHandRadius);
			GetGlobalVariables()->SetValue(className, "kOrbitTelegraphRadius", kOrbitTelegraphRadius);
			GetGlobalVariables()->SetValue(className, "kOrbitHandLowerTime", kOrbitHandLowerTime);
			GetGlobalVariables()->SetValue(className, "kOrbitHandWarningTime", kOrbitHandWarningTime);
			GetGlobalVariables()->SetValue(className, "kOrbitHandTime", kOrbitHandTime);
			GetGlobalVariables()->SetValue(className, "kOrbitHandRevolutions", kOrbitHandRevolutions);
			GetGlobalVariables()->SetValue(className, "kAlternatingSlamCount", kAlternatingSlamCount);
			GetGlobalVariables()->SetValue(className, "kDoubleRocketCount", kDoubleRocketCount);
			GetGlobalVariables()->SetValue(className, "kTripleShockWaveInterval", kTripleShockWaveInterval);
			GetGlobalVariables()->SetValue(className, "kTripleShockWaveHandHopHeight", kTripleShockWaveHandHopHeight);
			GetGlobalVariables()->SetValue(className, "kTripleShockWaveRaiseRatio", kTripleShockWaveRaiseRatio);
		}

	}

	if (ImGui::CollapsingHeader("打ち返せるコマ射出", ImGuiTreeNodeFlags_DefaultOpen)) {
		bool changed = ImGui::DragFloat("射出前の予兆時間", &kKomaShotPrepareTime, 0.01f);
		changed = ImGui::DragFloat("射出速度", &kKomaShotSpeed, 0.1f) || changed;
		changed = ImGui::DragFloat("プレイヤー横吹き飛ばし速度", &kKomaShotPlayerKnockbackSpeed, 0.1f) || changed;
		changed = ImGui::DragFloat("打ち返した速度", &kKomaReflectSpeed, 0.1f) || changed;
		changed = ImGui::DragFloat("ボス方向へ補正する角度", &kKomaReflectCorrectionAngle, 0.5f) || changed;
		changed = ImGui::DragFloat("コマ衝突時の分岐角度", &kKomaCollisionSplitAngle, 0.5f) || changed;
		changed = ImGui::DragFloat("予測線の幅", &kKomaShotTelegraphWidth, 0.1f) || changed;
		changed = ImGui::DragFloat("追尾時間の割合", &kKomaShotTrackingRatio, 0.01f, 0.0f, 1.0f) || changed;
		changed = ImGui::DragFloat("点滅開始速度", &kKomaShotBlinkStartSpeed, 0.1f) || changed;
		changed = ImGui::DragFloat("射出直前の点滅速度", &kKomaShotBlinkEndSpeed, 0.1f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kKomaShotPrepareTime", kKomaShotPrepareTime);
			GetGlobalVariables()->SetValue(className, "kKomaShotSpeed", kKomaShotSpeed);
			GetGlobalVariables()->SetValue(className, "kKomaShotPlayerKnockbackSpeed", kKomaShotPlayerKnockbackSpeed);
			GetGlobalVariables()->SetValue(className, "kKomaReflectSpeed", kKomaReflectSpeed);
			GetGlobalVariables()->SetValue(className, "kKomaReflectCorrectionAngle", kKomaReflectCorrectionAngle);
			GetGlobalVariables()->SetValue(className, "kKomaCollisionSplitAngle", kKomaCollisionSplitAngle);
			GetGlobalVariables()->SetValue(className, "kKomaShotTelegraphWidth", kKomaShotTelegraphWidth);
			GetGlobalVariables()->SetValue(className, "kKomaShotTrackingRatio", kKomaShotTrackingRatio);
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
	return hands_.GetAttackColliders();
}

std::array<Collider*, 2> Boss::GetHandBodyColliders() {
	return hands_.GetBodyColliders();
}

// ============================================================
// ロックオン候補
// ============================================================

std::array<LockOnTarget, 2> Boss::GetLockOnTargets() const {
	const size_t lowestKomaIndex = GetLowestStackedKomaIndex();
	const Transform* lowestKomaTransform = lowestKomaIndex < activeKomaCount_ ? &komaTransforms_[lowestKomaIndex] : nullptr;
	return { LockOnTarget{ lowestKomaTransform, kKomaLockOnRadius }, LockOnTarget{ &headTransform_, kHeadLockOnRadius } };
}
