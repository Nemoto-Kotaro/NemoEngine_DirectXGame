#include "Boss.h"
#include <algorithm>

using namespace NemoEngine;

void Boss::Initialize(const std::map<std::string, Model*>& models) {
	models_[kKomaModelName] = models.at(kKomaModelName);
	models_[kKomaHeadModelName] = models.at(kKomaHeadModelName);

	// プレイヤーの正面に置く。後でボス出現演出の開始位置にも使う。
	worldTransform_.translate = { 0.0f, 0.0f, 8.0f };
	SetStackTransforms();

	for (size_t i = 0; i < kKomaCount; ++i) {
		komaColliders_[i].SetOwner(this);
		komaColliders_[i].SetShape(std::make_unique<CylinderShape>(2.0f, kKomaHalfHeight));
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
	blockingCollider_.SetMask(CollisionLayer_Player);

	SetHeadOnlyTransform();
	ConfigureBlockingCollider();
	komaStates_.fill(KomaState::kHidden);
	for (Collider& collider : komaColliders_) {
		collider.SetEnabled(false);
	}
	headCollider_.SetEnabled(true);
}

void Boss::Update() {
	ImGuiSetting();

	if (IsKeyTrigger(DIK_H)) {
		StartKomaSpawn();
	}

	UpdateKomaSpawn();
	UpdateKomaStates();
}

// ============================================================
// 調整値の登録と適用
// ============================================================

void Boss::RegisterGlobalVariables() {
	GetGlobalVariables()->CreatGroup(className);
	GetGlobalVariables()->AddItem(className, "kKomaLaunchSpeed", kKomaLaunchSpeed);
}

void Boss::ApplyGlobalVariables() {
	kKomaLaunchSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaLaunchSpeed");
}

void Boss::Draw() {
	for (size_t i = 0; i < kKomaCount; ++i) {
		if (isKomaVisible_[i]) {
			DrawModel(*models_.at(kKomaModelName), komaTransforms_[i]);
		}
	}
	DrawModel(*models_.at(kKomaHeadModelName), headTransform_);
}

// ============================================================
// 出現演出
// ============================================================

void Boss::StartKomaSpawn() {
	const bool canStartFromHeadOnly = spawnPhase_ == SpawnPhase::kHeadOnly;
	const bool canRestartAfterAllKoma = spawnPhase_ == SpawnPhase::kComplete && GetLowestStackedKomaIndex() == kKomaCount && !isHeadFalling_;
	if (!canStartFromHeadOnly && !canRestartAfterAllKoma) {
		return;
	}

	komaStates_.fill(KomaState::kHidden);
	isKomaVisible_.fill(false);
	for (Collider& collider : komaColliders_) {
		collider.SetEnabled(false);
	}
	SetHeadOnlyTransform();
	headCollider_.SetEnabled(true);
	ConfigureBlockingCollider();
	spawnedKomaCount_ = 0;
	spawnTimer_ = 0.0f;
	spawnPhase_ = SpawnPhase::kInterval;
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

bool Boss::HitKoma(const Collider* collider, const Vector3& direction) {
	if (spawnPhase_ != SpawnPhase::kComplete) {
		return false;
	}

	for (size_t i = 0; i < kKomaCount; ++i) {
		if (collider != &komaColliders_[i] || i != GetLowestStackedKomaIndex()) {
			continue;
		}

		LaunchKoma(i, direction);
		return true;
	}

	return false;
}

bool Boss::HitByAttack(const Collider* collider, const Vector3& direction) {
	const bool canStartFromHeadOnly = spawnPhase_ == SpawnPhase::kHeadOnly;
	const bool canRestartAfterAllKoma = spawnPhase_ == SpawnPhase::kComplete && GetLowestStackedKomaIndex() == kKomaCount && !isHeadFalling_;
	if (collider == &headCollider_ && (canStartFromHeadOnly || canRestartAfterAllKoma)) {
		StartKomaSpawn();
		return true;
	}

	return HitKoma(collider, direction);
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
	const float overshootT = t - 1.0f;
	const float riseT = 1.0f + 2.70158f * overshootT * overshootT * overshootT + 1.70158f * overshootT * overshootT;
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
	if (spawnedKomaCount_ >= kKomaCount) {
		SetStackTransforms();
		komaStates_.fill(KomaState::kStacked);
		EnableStackColliders(true);
		ConfigureBlockingCollider();
		spawnPhase_ = SpawnPhase::kComplete;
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
	for (size_t i = 0; i < kKomaCount; ++i) {
		if (komaStates_[i] == KomaState::kLaunched) {
			Vector3 horizontalOffset = komaTransforms_[i].translate - arenaCenter_;
			horizontalOffset.y = 0.0f;
			if (Vector3Math::Length(horizontalOffset) >= arenaRadius_) {
				komaVelocities_[i].y += kKomaLaunchGravity * GetDeltaTime();
			}
			komaTransforms_[i].translate += komaVelocities_[i] * GetDeltaTime();

			horizontalOffset = komaTransforms_[i].translate - arenaCenter_;
			horizontalOffset.y = 0.0f;
			if (Vector3Math::Length(horizontalOffset) >= arenaRadius_ + kKomaDespawnDistance || komaTransforms_[i].translate.y < -10.0f) {
				komaStates_[i] = KomaState::kHidden;
				isKomaVisible_[i] = false;
			}
		} else if (komaStates_[i] == KomaState::kFalling) {
			UpdateFallingKoma(i);
		}
	}

	if (isHeadFalling_) {
		UpdateFallingHead();
	}
}

void Boss::LaunchKoma(size_t index, const Vector3& direction) {
	Vector3 launchDirection = direction;
	launchDirection.y = 0.0f;
	if (Vector3Math::LengthSq(launchDirection) <= 0.0001f) {
		launchDirection = { 0.0f, 0.0f, 1.0f };
	}
	launchDirection = Vector3Math::Normalize(launchDirection);

	komaStates_[index] = KomaState::kLaunched;
	komaVelocities_[index] = launchDirection * kKomaLaunchSpeed;
	komaColliders_[index].SetEnabled(false);

	for (size_t i = index + 1; i < kKomaCount; ++i) {
		if (komaStates_[i] == KomaState::kStacked) {
			StartFallingKoma(i, kKomaFallDelay * static_cast<float>(i - index - 1));
		}
	}
	StartFallingHead(kKomaFallDelay * static_cast<float>(kKomaCount - index - 1));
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
	const float overshootT = t - 1.0f;
	const float fallT = 1.0f + 2.70158f * overshootT * overshootT * overshootT + 1.70158f * overshootT * overshootT;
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
	const float overshootT = t - 1.0f;
	const float fallT = 1.0f + 2.70158f * overshootT * overshootT * overshootT + 1.70158f * overshootT * overshootT;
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
	for (size_t i = 0; i < kKomaCount; ++i) {
		if (komaStates_[i] == KomaState::kStacked) {
			return i;
		}
	}
	return kKomaCount;
}

void Boss::ConfigureBlockingCollider() {
	const float topY = headTransform_.translate.y - worldTransform_.translate.y + kHeadCenterFromOrigin + kHeadHalfHeight;
	blockingCollider_.SetShape(std::make_unique<CylinderShape>(2.0f, topY * 0.5f));
	blockingCollider_.SetOffset({ 0.0f, topY * 0.5f, 0.0f });
	blockingCollider_.SetEnabled(true);
}

void Boss::EnableStackColliders(bool enabled) {
	for (size_t i = 0; i < kKomaCount; ++i) {
		komaColliders_[i].SetOffset(komaTransforms_[i].translate - worldTransform_.translate);
		komaColliders_[i].SetEnabled(enabled);
	}
	headCollider_.SetOffset(headTransform_.translate - worldTransform_.translate + Vector3{ 0.0f, kHeadCenterFromOrigin, 0.0f });
	headCollider_.SetEnabled(enabled);
}

void Boss::ImGuiSetting() {
#ifdef USE_IMGUI
	ImGui::Begin("Boss Setting");
	ImGui::Text("H: Start Koma Spawn");
	ImGui::DragFloat("Spawn Interval", &kSpawnInterval, 0.01f, 0.0f, 1.0f);
	ImGui::DragFloat("Spawn Rise Time", &kSpawnRiseTime, 0.01f, 0.05f, 2.0f);
	ImGui::SeparatorText("Koma Launch");
	if (ImGui::DragFloat("Launch Speed", &kKomaLaunchSpeed, 0.1f, 0.0f, 60.0f)) {
		GetGlobalVariables()->SetValue(className, "kKomaLaunchSpeed", kKomaLaunchSpeed);
	}
	ImGui::DragFloat("Outside Gravity", &kKomaLaunchGravity, 0.1f, -60.0f, 0.0f);
	ImGui::DragFloat("Despawn Distance", &kKomaDespawnDistance, 0.1f, 0.0f, 50.0f);
	ImGui::DragFloat("Fall Delay", &kKomaFallDelay, 0.01f, 0.0f, 1.0f);
	ImGui::DragFloat("Fall Time", &kKomaFallTime, 0.01f, 0.05f, 2.0f);
	if (ImGui::Button("Start Koma Spawn")) {
		StartKomaSpawn();
	}
	ImGui::End();
#endif
}

void Boss::SetStackTransforms() {
	// 通常コマのOBJは中心原点なので、最下段の底面が groundY (= worldTransform_.translate.y) に触れるように置く。
	for (size_t i = 0; i < kKomaCount; ++i) {
		komaTransforms_[i] = Transform::Identity();
		komaTransforms_[i].translate = worldTransform_.translate;
		komaTransforms_[i].translate.y += kKomaHalfHeight + kKomaHeight * static_cast<float>(i);
	}

	// 頭コマは下端位置が通常コマと揃うように作られている。
	// そのため最上段コマの上面に、頭コマの下端をぴったり置く。
	headTransform_ = Transform::Identity();
	headTransform_.translate = worldTransform_.translate;
	headTransform_.translate.y += kKomaHeight * static_cast<float>(kKomaCount) + kHeadBottomFromOrigin;
}

// ============================================================
// コマCollider
// ============================================================

std::array<Collider*, 3> Boss::GetKomaColliders() {
	std::array<Collider*, kKomaCount> colliders{};
	for (size_t i = 0; i < kKomaCount; ++i) {
		colliders[i] = &komaColliders_[i];
	}
	return colliders;
}

// ============================================================
// ロックオン候補
// ============================================================

std::array<const Transform*, 2> Boss::GetLockOnTargets() const {
	const size_t lowestKomaIndex = GetLowestStackedKomaIndex();
	const Transform* lowestKomaTransform = lowestKomaIndex < kKomaCount ? &komaTransforms_[lowestKomaIndex] : nullptr;
	return { lowestKomaTransform, &headTransform_ };
}
