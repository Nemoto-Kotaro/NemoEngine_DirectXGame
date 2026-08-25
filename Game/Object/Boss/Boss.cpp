#include "Boss.h"
#include "Game/Object/Projectile/ShockWave.h"
#include <algorithm>
#include <cmath>
#include <numbers>

using namespace NemoEngine;

void Boss::Initialize(const std::map<std::string, Model*>& models) {
	models_[kKomaModelName] = models.at(kKomaModelName);
	models_[kKomaHeadModelName] = models.at(kKomaHeadModelName);
	// プレイヤーの正面に置く。後でボス出現演出の開始位置にも使う。
	worldTransform_.translate = { 0.0f, 0.0f, 8.0f };
	displayTransform_ = worldTransform_;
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

	fistModel_ = CreatePrimitiveModel(PrimitiveType::Sphere);
	fistModel_.subMeshes_[0].material.psoName = "Opaque";
	fistModel_.subMeshes_[0].material.color = { 0.85f, 0.18f, 0.18f, 1.0f };
	fistTransform_ = Transform::Identity();
	fistTransform_.scale = { kFistRadius, kFistRadius, kFistRadius };
	fistTransform_.translate = worldTransform_.translate + Vector3{ 3.5f, 2.0f, 0.0f };
	fistCollider_.SetOwner(this);
	fistCollider_.SetShape(std::make_unique<SphereShape>(kFistRadius));
	fistCollider_.SetLayer(CollisionLayer_BossAttack);
	fistCollider_.SetMask(CollisionLayer_Player);
	fistCollider_.SetEnabled(false);
	fistTargetMarkerSprite_.texture_ = TextureLoad("resources/Textures/Lockon.png");
	fistTargetMarkerSprite_.material_.psoName = "Transparent";
	fistTargetMarkerSprite_.material_.color = { 1.0f, 0.2f, 0.2f, 0.85f };
	// BTは攻撃単位を選択し、攻撃中の各フェーズはBoss側で継続して更新する。
	behaviorTree_.RegisterAction("BallSlam", [this]() { return UpdateFistAttack(); });
	behaviorTree_.LoadBT(kBehaviorTreeFilePath);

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
	fistCollider_.SetSphereRadius(kFistRadius);
	UpdateKomaSpawn();
	UpdateKomaStates();
	if (isActive_) {
		behaviorTree_.Tick();
	} else {
		StopFistAttack();
	}
}

// ============================================================
// 調整値の登録と適用
// ============================================================

void Boss::RegisterGlobalVariables() {
	GetGlobalVariables()->CreatGroup(className);
	GetGlobalVariables()->AddItem(className, "kKomaLaunchSpeed", kKomaLaunchSpeed);
	GetGlobalVariables()->AddItem(className, "kFistRadius", kFistRadius);
	GetGlobalVariables()->AddItem(className, "kFistRaiseHeight", kFistRaiseHeight);
	GetGlobalVariables()->AddItem(className, "kFistRaiseTime", kFistRaiseTime);
	GetGlobalVariables()->AddItem(className, "kFistSlamTime", kFistSlamTime);
	GetGlobalVariables()->AddItem(className, "kFistCooldownTime", kFistCooldownTime);
	GetGlobalVariables()->AddItem(className, "kFistShakeAmplitude", kFistShakeAmplitude);
	GetGlobalVariables()->AddItem(className, "kFistShakeFrequency", kFistShakeFrequency);
	GetGlobalVariables()->AddItem(className, "kFistTargetMarkerScale", kFistTargetMarkerScale);
	GetGlobalVariables()->AddItem(className, "kFistTargetMarkerColor", kFistTargetMarkerColor);
	GetGlobalVariables()->AddItem(className, "kFistTargetMarkerAlpha", kFistTargetMarkerAlpha);
	GetGlobalVariables()->AddItem(className, "kFistDamage", kFistDamage);
}

void Boss::ApplyGlobalVariables() {
	kKomaLaunchSpeed = GetGlobalVariables()->GetValue<float>(className, "kKomaLaunchSpeed");
	kFistRadius = GetGlobalVariables()->GetValue<float>(className, "kFistRadius");
	kFistRaiseHeight = GetGlobalVariables()->GetValue<float>(className, "kFistRaiseHeight");
	kFistRaiseTime = GetGlobalVariables()->GetValue<float>(className, "kFistRaiseTime");
	kFistSlamTime = GetGlobalVariables()->GetValue<float>(className, "kFistSlamTime");
	kFistCooldownTime = GetGlobalVariables()->GetValue<float>(className, "kFistCooldownTime");
	kFistShakeAmplitude = GetGlobalVariables()->GetValue<float>(className, "kFistShakeAmplitude");
	kFistShakeFrequency = GetGlobalVariables()->GetValue<float>(className, "kFistShakeFrequency");
	kFistTargetMarkerScale = GetGlobalVariables()->GetValue<float>(className, "kFistTargetMarkerScale");
	kFistTargetMarkerColor = GetGlobalVariables()->GetValue<Vector3>(className, "kFistTargetMarkerColor");
	kFistTargetMarkerAlpha = GetGlobalVariables()->GetValue<float>(className, "kFistTargetMarkerAlpha");
	kFistDamage = GetGlobalVariables()->GetValue<int32_t>(className, "kFistDamage");
}

void Boss::Draw() {
	for (size_t i = 0; i < kKomaCount; ++i) {
		if (isKomaVisible_[i]) {
			DrawModel(*models_.at(kKomaModelName), MakeDisplayTransform(komaTransforms_[i]));
		}
	}
	DrawModel(*models_.at(kKomaHeadModelName), MakeDisplayTransform(headTransform_));
	if (isActive_) {
		DrawModel(fistModel_, MakeDisplayTransform(fistTransform_));
	}
	DrawFistTargetMarker();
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

void Boss::SetStackedState() {
	SetStackTransforms();
	isKomaVisible_.fill(true);
	komaStates_.fill(KomaState::kStacked);
	EnableStackColliders(true);
	headCollider_.SetEnabled(true);
	ConfigureBlockingCollider();
	spawnPhase_ = SpawnPhase::kComplete;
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

bool Boss::HitKoma(const Collider* collider, const Vector3& direction, const Vector3& contactPoint) {
	if (spawnPhase_ != SpawnPhase::kComplete) {
		return false;
	}

	for (size_t i = 0; i < kKomaCount; ++i) {
		if (collider != &komaColliders_[i] || i != GetLowestStackedKomaIndex()) {
			continue;
		}

		Vector3 hitDirection = direction;
		if (Vector3Math::LengthSq(hitDirection) <= 0.0001f) {
			hitDirection = { 0.0f, 0.0f, 1.0f };
		}
		hitDirection = Vector3Math::Normalize(hitDirection);
		komaHitEffectPosition_ = contactPoint;
		komaHitEffectDirection_ = -hitDirection;
		isKomaHitEffect_ = true;
		isAttackHit_ = true;

		LaunchKoma(i, direction);
		return true;
	}

	return false;
}

bool Boss::HitByAttack(const CollisionInfo& collisionInfo, const Vector3& direction) {
	const bool canStartFromHeadOnly = spawnPhase_ == SpawnPhase::kHeadOnly;
	const bool canRestartAfterAllKoma = spawnPhase_ == SpawnPhase::kComplete && GetLowestStackedKomaIndex() == kKomaCount && !isHeadFalling_;
	if (collisionInfo.other == &headCollider_ && (canStartFromHeadOnly || canRestartAfterAllKoma)) {
		isAttackHit_ = true;
		StartKomaSpawn();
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

// ============================================================
// 仮の球型拳攻撃
// ============================================================

void Boss::BeginFistRaise() {
	if (!playerTransform_) {
		return;
	}

	fistAttackPhase_ = FistAttackPhase::kRaise;
	fistAttackTimer_ = 0.0f;
	fistStartPosition_ = fistTransform_.translate;
	fistCollider_.SetEnabled(false);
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

	fistAttackTimer_ += GetDeltaTime();
	switch (fistAttackPhase_) {
	case FistAttackPhase::kRaise:
	{
		const float t = std::clamp(fistAttackTimer_ / (std::max)(kFistRaiseTime, 0.01f), 0.0f, 1.0f);
		Vector3 targetPosition = playerTransform_->translate;
		targetPosition.y += kFistRaiseHeight;
		fistTransform_.translate = fistStartPosition_ + (targetPosition - fistStartPosition_) * t;

		const float shakeStrength = t * kFistShakeAmplitude;
		const float shakeAngle = fistAttackTimer_ * kFistShakeFrequency;
		fistTransform_.translate.x += std::sin(shakeAngle) * shakeStrength;
		fistTransform_.translate.z += std::cos(shakeAngle * 1.37f) * shakeStrength;
		fistTargetMarkerPosition_ = playerTransform_->translate;
		fistTargetMarkerPosition_.y = 0.03f;
		isFistTargetMarkerVisible_ = t >= 0.35f;

		if (t >= 1.0f) {
			fistAttackPhase_ = FistAttackPhase::kSlam;
			fistAttackTimer_ = 0.0f;
			fistStartPosition_ = fistTransform_.translate;
			fistSlamTarget_ = fistTargetMarkerPosition_;
			fistSlamTarget_.y = kFistRadius;
		}
		break;
	}
	case FistAttackPhase::kSlam:
	{
		const float t = std::clamp(fistAttackTimer_ / (std::max)(kFistSlamTime, 0.01f), 0.0f, 1.0f);
		const float fallProgress = t * t;
		fistTransform_.translate = fistStartPosition_ + (fistSlamTarget_ - fistStartPosition_) * fallProgress;
		fistCollider_.SetEnabled(t >= 0.55f);

		if (t >= 1.0f) {
			fistAttackPhase_ = FistAttackPhase::kCooldown;
			fistAttackTimer_ = 0.0f;
			fistCollider_.SetEnabled(false);
			isFistTargetMarkerVisible_ = false;
			shockWaveRequestPosition_ = fistSlamTarget_;
			isShockWaveRequested_ = true;
		}
		break;
	}
	case FistAttackPhase::kCooldown:
		fistCollider_.SetEnabled(false);
		if (fistAttackTimer_ >= kFistCooldownTime) {
			fistAttackPhase_ = FistAttackPhase::kInactive;
			return NodeState::Success;
		}
		break;
	default:
		break;
	}

	UpdateFistCollider();
	return NodeState::Running;
}

void Boss::StopFistAttack() {
	behaviorTree_.ForceAbort();
	fistAttackPhase_ = FistAttackPhase::kInactive;
	fistCollider_.SetEnabled(false);
	isFistTargetMarkerVisible_ = false;
}

void Boss::UpdateFistCollider() {
	fistTransform_.scale = { kFistRadius, kFistRadius, kFistRadius };
	fistCollider_.SetOffset(fistTransform_.translate - worldTransform_.translate);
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

Transform Boss::MakeDisplayTransform(const Transform& transform) const {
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
	if (ImGui::CollapsingHeader("BTデバッグ")) {
		if (ImGui::Button("BT監視モードを開く")) {
			RegisterBehaviorTree("Boss", kBehaviorTreeFilePath);
			BehaviorTreeDebugModeStart("Boss", &behaviorTree_);
		}
	}

	if (ImGui::CollapsingHeader("コマの出現・吹き飛び")) {
		ImGui::DragFloat("出現の間隔", &kSpawnInterval, 0.01f, 0.0f, 1.0f);
		ImGui::DragFloat("出現の上昇時間", &kSpawnRiseTime, 0.01f, 0.05f, 2.0f);
		if (ImGui::DragFloat("コマの吹き飛び速度", &kKomaLaunchSpeed, 0.1f, 0.0f, 60.0f)) {
			GetGlobalVariables()->SetValue(className, "kKomaLaunchSpeed", kKomaLaunchSpeed);
		}
		ImGui::DragFloat("場外での重力", &kKomaLaunchGravity, 0.1f, -60.0f, 0.0f);
		ImGui::DragFloat("消滅までの距離", &kKomaDespawnDistance, 0.1f, 0.0f, 50.0f);
		ImGui::DragFloat("落下開始の遅れ", &kKomaFallDelay, 0.01f, 0.0f, 1.0f);
		ImGui::DragFloat("落下時間", &kKomaFallTime, 0.01f, 0.05f, 2.0f);
		if (ImGui::Button("コマ出現を開始")) {
			StartKomaSpawn();
		}
	}

	if (ImGui::CollapsingHeader("拳のたたきつけ", ImGuiTreeNodeFlags_DefaultOpen)) {
		const bool changed =
			ImGui::DragFloat("拳の半径", &kFistRadius, 0.01f, 0.1f, 3.0f) |
			ImGui::DragFloat("持ち上げ高さ", &kFistRaiseHeight, 0.1f, 1.0f, 20.0f) |
			ImGui::DragFloat("持ち上げ時間", &kFistRaiseTime, 0.01f, 0.05f, 3.0f) |
			ImGui::DragFloat("振り下ろし時間", &kFistSlamTime, 0.01f, 0.05f, 2.0f) |
			ImGui::DragFloat("次の攻撃までの時間", &kFistCooldownTime, 0.01f, 0.0f, 3.0f) |
			ImGui::DragFloat("予兆の振動幅", &kFistShakeAmplitude, 0.01f, 0.0f, 1.0f) |
			ImGui::DragFloat("予兆の振動速度", &kFistShakeFrequency, 1.0f, 0.0f, 100.0f) |
			ImGui::DragFloat("予兆マーカーの大きさ", &kFistTargetMarkerScale, 0.1f, 0.1f, 10.0f) |
			ImGui::ColorEdit3("予兆マーカーの色", &kFistTargetMarkerColor.x) |
			ImGui::DragFloat("予兆マーカーの透明度", &kFistTargetMarkerAlpha, 0.01f, 0.0f, 1.0f) |
			ImGui::DragInt("拳のダメージ", &kFistDamage, 1.0f, 1, 100);
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kFistRadius", kFistRadius);
			GetGlobalVariables()->SetValue(className, "kFistRaiseHeight", kFistRaiseHeight);
			GetGlobalVariables()->SetValue(className, "kFistRaiseTime", kFistRaiseTime);
			GetGlobalVariables()->SetValue(className, "kFistSlamTime", kFistSlamTime);
			GetGlobalVariables()->SetValue(className, "kFistCooldownTime", kFistCooldownTime);
			GetGlobalVariables()->SetValue(className, "kFistShakeAmplitude", kFistShakeAmplitude);
			GetGlobalVariables()->SetValue(className, "kFistShakeFrequency", kFistShakeFrequency);
			GetGlobalVariables()->SetValue(className, "kFistTargetMarkerScale", kFistTargetMarkerScale);
			GetGlobalVariables()->SetValue(className, "kFistTargetMarkerColor", kFistTargetMarkerColor);
			GetGlobalVariables()->SetValue(className, "kFistTargetMarkerAlpha", kFistTargetMarkerAlpha);
			GetGlobalVariables()->SetValue(className, "kFistDamage", kFistDamage);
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
