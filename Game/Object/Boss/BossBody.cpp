#include "Boss.h"
#include "Engine/Utility/Easing/Easing.h"
#include <algorithm>
#include <cmath>
#include <numbers>

using namespace NemoEngine;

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
		SoundPlay(*hitKomaSe_, kHitKomaSeVolume, false);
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
		SoundPlay(*lastAttackSe_, kLastAttackSeVolume, false);
		StartFinalLaunch(direction);
		return true;
	}

	const bool canStartFromHeadOnly = spawnPhase_ == SpawnPhase::kHeadOnly;
	const bool canRestartAfterAllKoma = spawnPhase_ == SpawnPhase::kComplete && GetLowestStackedKomaIndex() == activeKomaCount_ && !isHeadFalling_;
	if (collisionInfo.other == &headCollider_ && !isDefeated_ && (canStartFromHeadOnly || canRestartAfterAllKoma)) {
		isAttackHit_ = true;
		SoundPlay(*hitHeadSe_, kHitHeadSeVolume, false);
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
				phaseTransitionSafetyTimer_ = kPhaseTransitionSafetyTime;
				nextKomaCount_ = kPhaseKomaCounts[phaseIndex_];
				if (phaseIndex_ == 2) {
					forcedQueuedAction_ = kPincerActionIndex;
					actionsSinceKomaShot_ = 0;
				} else if (phaseIndex_ == 3) {
					forcedQueuedAction_ = kTripleShockWaveActionIndex;
				}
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
	StopFistAttack();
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
		if (!hands_.IsEntranceActive()) {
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
	SoundPlay(*spawnKomaSe_, kSpawnKomaSeVolume, false);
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
	pendingStackFallLaunchIndex_ = kMaxKomaCount;

	// 連続して下段が抜けた場合も、残っている枚数から本来の積層位置を求め直す。
	size_t stackRank = 0;
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		if (komaStates_[i] != KomaState::kStacked && komaStates_[i] != KomaState::kFalling) {
			continue;
		}

		const float targetY = worldTransform_.translate.y + kKomaHalfHeight + kKomaHeight * static_cast<float>(stackRank);
		StartFallingKoma(i, 0.0f, targetY);
		++stackRank;
	}

	const float headTargetY = worldTransform_.translate.y + kKomaHeight * static_cast<float>(stackRank) + kHeadBottomFromOrigin;
	StartFallingHead(0.0f, headTargetY);
}

void Boss::StartFallingKoma(size_t index, float delay, float targetY) {
	komaStates_[index] = KomaState::kFalling;
	komaColliders_[index].SetEnabled(false);
	komaFallingMotions_[index] = { delay, 0.0f, komaTransforms_[index].translate.y, targetY };
}

void Boss::StartFallingHead(float delay, float targetY) {
	isHeadFalling_ = true;
	headCollider_.SetEnabled(false);
	headFallingMotion_ = { delay, 0.0f, headTransform_.translate.y, targetY };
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

size_t Boss::GetLowestRemainingKomaIndex() const {
	for (size_t i = 0; i < activeKomaCount_; ++i) {
		if (komaStates_[i] == KomaState::kStacked || komaStates_[i] == KomaState::kFalling) {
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
