#include "Player.h"
#include "Game/Object/Boss/Boss.h"
#include "Game/Initialize/InitializeGame.h"
#include <algorithm>

using namespace NemoEngine;

//====================================================
//初期化:更新:描画
//====================================================

void Player::Initialize(const std::map<std::string, Model*>& models) {
	ApplyGlobalVariables();
	attackSe_ = &LoadGameSound("resources/Sounds/PlayerAttack.mp3");
	jumpSe_ = &LoadGameSound("resources/Sounds/PlayerJump.mp3");
	damageSe_ = &LoadGameSound("resources/Sounds/PlayerDamage.mp3");
	deathSe_ = &LoadGameSound("resources/Sounds/PlayerDeath.mp3");
	health_ = kMaxHealth;
	invincibleTimer_ = 0.0f;
	hitStateTimer_ = 0.0f;
	deathStateTimer_ = 0.0f;
	isDead_ = false;
	isDeathMotionFinished_ = false;
	isExternalKnockbackActive_ = false;

	terrainCollider_.SetOwner(this);
	terrainCollider_.SetShape(std::make_unique<SphereShape>(kColliderRadius));
	terrainCollider_.SetLayer(CollisionLayer_Player);
	terrainCollider_.SetMask(CollisionLayer_BossBody | CollisionLayer_BossHand);

	hitCollider_.SetOwner(this);
	hitCollider_.SetShape(std::make_unique<SphereShape>(kHitColliderRadius));
	hitCollider_.SetOffset({ 0.0f, kHitColliderOffsetY, 0.0f });
	hitCollider_.SetLayer(CollisionLayer_PlayerHit);
	hitCollider_.SetMask(CollisionLayer_BossAttack | CollisionLayer_BossShockWave | CollisionLayer_BossProjectile);

	attackCollider_.SetOwner(this);
	attackCollider_.SetShape(std::make_unique<SphereShape>(kAttackColliderRadius));
	attackCollider_.SetOffset(kAttackColliderWeaponPoint);
	attackCollider_.SetLayer(CollisionLayer_PlayerAttack);
	attackCollider_.SetMask(CollisionLayer_BossBody | CollisionLayer_BossProjectile);
	attackCollider_.SetEnabled(false);


	playerModelParent_.Initialize(&worldTransform_);
	models_[playerModelName_] = models.at(playerModelName_);
	modelTransforms_[playerModelName_];

	leftHandParent_.Initialize(&worldTransform_);
	models_[leftHandName_] = models.at(leftHandName_);
	modelTransforms_[leftHandName_];

	rightHandParent_.Initialize(&worldTransform_);
	models_[rightHandName_] = models.at(rightHandName_);
	modelTransforms_[rightHandName_];

	weaponParent_.Initialize(&worldTransform_);
	models_[weaponName] = models.at(weaponName);
	modelTransforms_[weaponName];

	for (const auto& model : models_) {
		std::vector<Vector4>& baseColors = modelBaseColors_[model.first];
		for (const SubMesh& subMesh : model.second->subMeshes_) {
			baseColors.push_back(subMesh.material.color);
		}

	}

	// 最初のUpdate前から地面用Sphereが接地した高さになるようにする。
	localTransform_.translate.y = kColliderRadius;
	isGrounded_ = true;
	InitializeFloatingGimmick();
	UpdateFloatingGimmick();
	PostUpdate();
}

void Player::Update() {
	ImGuiSetting();
	terrainCollider_.SetSphereRadius(kColliderRadius);
	hitCollider_.SetSphereRadius(kHitColliderRadius);
	hitCollider_.SetOffset({ 0.0f, kHitColliderOffsetY, 0.0f });
	isMoving_ = false;
	invincibleTimer_ = (std::max)(0.0f, invincibleTimer_ - GetDeltaTime());
	UpdateInvincibleBlink();

	if (behaviorRequest_) {
		behavior_ = behaviorRequest_.value();

		switch (behavior_) {
			case Player::Behavior::kRoot:
			BehaviorRootInitialize();
			break;
			case Player::Behavior::kAttack:
			BehaviorAttackInitialize();
			break;
			case Player::Behavior::kHit:
			BehaviorHitInitialize();
			break;
			case Player::Behavior::kDead:
			BehaviorDeadInitialize();
			break;
			default:
			break;
		}

		behaviorRequest_ = std::nullopt;
	}

	switch (behavior_) {
		case Player::Behavior::kRoot:
		BehaviorRootUpdate();
		break;
		case Player::Behavior::kAttack:
		BehaviorAttackUpdate();
		break;
		case Player::Behavior::kHit:
		BehaviorHitUpdate();
		break;
		case Player::Behavior::kDead:
		BehaviorDeadUpdate();
		break;
		default:
		break;
	}

	if (behavior_ != Behavior::kDead) {
		if (isExternalKnockbackActive_) {
			UpdateExternalKnockback();
		} else {
			UpdateVerticalMovement();
		}

	}

	UpdateAttackCollider();
}

// ============================================================
// 体力と被弾
// ============================================================

bool Player::TakeDamage(int32_t damage) {
	if (damage <= 0 || isDead_ || IsInvincible()) {
		return false;
	}

	health_ = (std::max)(0, health_ - damage);
	invincibleTimer_ = kInvincibleTime;

	if (health_ == 0) {
		SoundPlay(*deathSe_, kDeathSeVolume, false);
		isDead_ = true;
		isDeathMotionFinished_ = false;
		behaviorRequest_ = Behavior::kDead;
	} else {
		SoundPlay(*damageSe_, kDamageSeVolume, false);
		behaviorRequest_ = Behavior::kHit;
	}

	return true;
}

void Player::ApplyKnockback(const Vector3& direction, float speed, float elevationAngle) {
	if (isDead_) {
		return;
	}

	Vector3 horizontalDirection = direction;
	horizontalDirection.y = 0.0f;
	if (Vector3Math::LengthSq(horizontalDirection) <= 0.0001f) {
		return;
	}

	const float horizontalSpeed = std::cos(elevationAngle) * speed;
	knockbackVelocity_ = Vector3Math::Normalize(horizontalDirection) * horizontalSpeed;
	knockbackVelocity_.y = std::sin(elevationAngle) * speed;
	isExternalKnockbackActive_ = true;
	velocity_.y = 0.0f;
	isGrounded_ = false;
}

void Player::StartDeathMotionPreview() {
	if (isDead_) {
		return;
	}

	isDeathMotionPreview_ = true;
	isDeathMotionFinished_ = false;
	behaviorRequest_ = Behavior::kDead;
}

void Player::PostUpdate() {
	worldTransform_ = localTransform_;
	modelTransforms_[playerModelName_] = playerModelParent_.EvaluateParentTransform() * playerModelLocalTransform_;
	modelTransforms_[leftHandName_] = leftHandParent_.EvaluateParentTransform() * leftHandLocalTransform_;
	modelTransforms_[rightHandName_] = rightHandParent_.EvaluateParentTransform() * rightHandLocalTransform_;
	modelTransforms_[weaponName] = weaponParent_.EvaluateParentTransform() * weaponLocalTransform_;
}

// ============================================================
// フィールド境界
// ============================================================

void Player::ConstrainToCircle(const Vector3& center, float radius) {
	Vector3 offset = localTransform_.translate - center;
	offset.y = 0.0f;

	const float maxDistance = (std::max)(0.0f, radius - kColliderRadius);
	const float distance = Vector3Math::Length(offset);
	if (distance <= maxDistance || distance <= 0.0001f) {
		return;
	}

	offset = Vector3Math::Normalize(offset) * maxDistance;
	localTransform_.translate.x = center.x + offset.x;
	localTransform_.translate.z = center.z + offset.z;
}

void Player::Draw() {
	for (const auto& model : models_) {
		const std::string& name = model.first;
		if (weaponName != name || (behavior_ == Behavior::kAttack)) {
			DrawModel(*model.second, modelTransforms_[name]);
		}

	}

}

// ============================================================
// 衝突処理
// ============================================================

void Player::OnCollision(const CollisionInfo& collisionInfo) {
	if (collisionInfo.self == &attackCollider_) {
		auto* boss = dynamic_cast<Boss*>(collisionInfo.other->GetOwner());
		if (boss) {
			// 武器の攻撃コライダー中心から、実際に当たった部位の中心へ向かうXZ方向を使う。
			const Vector3 weaponCenter = attackCollider_.GetWorldSphere().center;
			Vector3 hitTargetCenter{};
			switch (collisionInfo.other->GetShapeType()) {
			case CollisionShapeType::Sphere:
				hitTargetCenter = collisionInfo.other->GetWorldSphere().center;
				break;
			case CollisionShapeType::Cylinder:
				hitTargetCenter = collisionInfo.other->GetWorldCylinder().center;
				break;
			case CollisionShapeType::Ring:
				hitTargetCenter = collisionInfo.other->GetWorldRing().center;
				break;
			case CollisionShapeType::AABB:
			{
				const AABB aabb = collisionInfo.other->GetWorldAABB();
				hitTargetCenter = (aabb.min + aabb.max) * 0.5f;
				break;
			}

			}

			Vector3 attackDirection = hitTargetCenter - weaponCenter;
			attackDirection.y = 0.0f;
			boss->HitByAttack(collisionInfo, attackDirection);
		}

		return;
	}

	if (collisionInfo.self == &hitCollider_ && (collisionInfo.other->GetLayer() == CollisionLayer_BossAttack || collisionInfo.other->GetLayer() == CollisionLayer_BossProjectile)) {
		auto* boss = dynamic_cast<Boss*>(collisionInfo.other->GetOwner());
		if (boss) {
			TakeDamage(boss->GetFistDamage());
			if (collisionInfo.other->GetLayer() == CollisionLayer_BossProjectile) {
				Vector3 sideDirection{};
				if (boss->GetKomaShotSideDirection(collisionInfo.other, localTransform_.translate, sideDirection)) {
					ApplyKnockback(sideDirection, boss->GetKomaShotPlayerKnockbackSpeed());
				}

			}

		}

		return;
	}

	if (collisionInfo.self != &terrainCollider_ || (collisionInfo.other->GetLayer() != CollisionLayer_BossBody && collisionInfo.other->GetLayer() != CollisionLayer_BossHand)) {
		return;
	}

	if (isExternalKnockbackActive_) {
		return;
	}

	const float pushBackDistance = collisionInfo.penetration + 0.001f;
	if (collisionInfo.normal.y > 0.5f) {
		localTransform_.translate.y += pushBackDistance;
		velocity_.y = 0.0f;
		isGrounded_ = true;
		return;
	}

	if (collisionInfo.normal.y < -0.5f) {
		if (isGrounded_ && TryPushOutSideways(collisionInfo)) {
			return;
		}

		localTransform_.translate.y -= pushBackDistance;
		if (velocity_.y > 0.0f) {
			velocity_.y = 0.0f;
		}

		return;
	}

	localTransform_.translate.x += collisionInfo.normal.x * pushBackDistance;
	localTransform_.translate.z += collisionInfo.normal.z * pushBackDistance;
}

//====================================================
//調整値の登録と適応関数
//====================================================


void Player::RegisterGlobalVariables() {
	GetGlobalVariables()->CreatGroup(className);

	GetGlobalVariables()->AddItem(className, "kColliderRadius", kColliderRadius);
	GetGlobalVariables()->AddItem(className, "kHitColliderRadius", kHitColliderRadius);
	GetGlobalVariables()->AddItem(className, "kHitColliderOffsetY", kHitColliderOffsetY);
	GetGlobalVariables()->AddItem(className, "kCharacterSpeed", kCharacterSpeed);
	GetGlobalVariables()->AddItem(className, "kFloatingCycle", kFloatingCycle);
	GetGlobalVariables()->AddItem(className, "kFloatingAmplitude", kFloatingAmplitude);
	GetGlobalVariables()->AddItem(className, "kHandIdleYawAngle", kHandIdleYawAngle);
	GetGlobalVariables()->AddItem(className, "kLeftHandIdlePosition", kLeftHandIdlePosition);
	GetGlobalVariables()->AddItem(className, "kRightHandIdlePosition", kRightHandIdlePosition);
	GetGlobalVariables()->AddItem(className, "kJumpSpeed", kJumpSpeed);
	GetGlobalVariables()->AddItem(className, "kMaxHealth", kMaxHealth);
	GetGlobalVariables()->AddItem(className, "kInvincibleTime", kInvincibleTime);
	GetGlobalVariables()->AddItem(className, "kInvincibleBlinkCycle", kInvincibleBlinkCycle);
	GetGlobalVariables()->AddItem(className, "kHitStateTime", kHitStateTime);
	GetGlobalVariables()->AddItem(className, "kHitTiltAngle", kHitTiltAngle);
	GetGlobalVariables()->AddItem(className, "kHitSquashScale", kHitSquashScale);
	GetGlobalVariables()->AddItem(className, "kDeathSpinTime", kDeathSpinTime);
	GetGlobalVariables()->AddItem(className, "kDeathFallTime", kDeathFallTime);
	GetGlobalVariables()->AddItem(className, "kDeathSpinAngle", kDeathSpinAngle);
	GetGlobalVariables()->AddItem(className, "kChargeTime", kChargeTime);
	GetGlobalVariables()->AddItem(className, "kAttackTime", kAttackTime);
	GetGlobalVariables()->AddItem(className, "kRecoveryTime", kRecoveryTime);
	GetGlobalVariables()->AddItem(className, "weaponStartAngle", weaponStartAngle);
	GetGlobalVariables()->AddItem(className, "weaponChargeTargetAngle", weaponChargeTargetAngle);
	GetGlobalVariables()->AddItem(className, "weaponAttackTargetAngle", weaponAttackTargetAngle);
	GetGlobalVariables()->AddItem(className, "weaponRecoveryTargetAngle", weaponRecoveryTargetAngle);
	GetGlobalVariables()->AddItem(className, "kWeaponLeftHandGrip", kWeaponLeftHandGrip);
	GetGlobalVariables()->AddItem(className, "kWeaponRightHandGrip", kWeaponRightHandGrip);
	GetGlobalVariables()->AddItem(className, "kAttackSeVolume", kAttackSeVolume);
	GetGlobalVariables()->AddItem(className, "kJumpSeVolume", kJumpSeVolume);
	GetGlobalVariables()->AddItem(className, "kDamageSeVolume", kDamageSeVolume);
	GetGlobalVariables()->AddItem(className, "kDeathSeVolume", kDeathSeVolume);
}

void Player::ApplyGlobalVariables() {
	kColliderRadius = GetGlobalVariables()->GetValue<float>(className, "kColliderRadius");
	kHitColliderRadius = GetGlobalVariables()->GetValue<float>(className, "kHitColliderRadius");
	kHitColliderOffsetY = GetGlobalVariables()->GetValue<float>(className, "kHitColliderOffsetY");
	kCharacterSpeed = GetGlobalVariables()->GetValue<float>(className, "kCharacterSpeed");
	kFloatingCycle = GetGlobalVariables()->GetValue<float>(className, "kFloatingCycle");
	kFloatingAmplitude = GetGlobalVariables()->GetValue<float>(className, "kFloatingAmplitude");
	kHandIdleYawAngle = GetGlobalVariables()->GetValue<float>(className, "kHandIdleYawAngle");
	kLeftHandIdlePosition = GetGlobalVariables()->GetValue<Vector3>(className, "kLeftHandIdlePosition");
	kRightHandIdlePosition = GetGlobalVariables()->GetValue<Vector3>(className, "kRightHandIdlePosition");
	kJumpSpeed = GetGlobalVariables()->GetValue<float>(className, "kJumpSpeed");
	kMaxHealth = GetGlobalVariables()->GetValue<int32_t>(className, "kMaxHealth");
	kInvincibleTime = GetGlobalVariables()->GetValue<float>(className, "kInvincibleTime");
	kInvincibleBlinkCycle = GetGlobalVariables()->GetValue<float>(className, "kInvincibleBlinkCycle");
	kHitStateTime = GetGlobalVariables()->GetValue<float>(className, "kHitStateTime");
	kHitTiltAngle = GetGlobalVariables()->GetValue<float>(className, "kHitTiltAngle");
	kHitSquashScale = GetGlobalVariables()->GetValue<float>(className, "kHitSquashScale");
	kDeathSpinTime = GetGlobalVariables()->GetValue<float>(className, "kDeathSpinTime");
	kDeathFallTime = GetGlobalVariables()->GetValue<float>(className, "kDeathFallTime");
	kDeathSpinAngle = GetGlobalVariables()->GetValue<float>(className, "kDeathSpinAngle");
	kChargeTime = GetGlobalVariables()->GetValue<float>(className, "kChargeTime");
	kAttackTime = GetGlobalVariables()->GetValue<float>(className, "kAttackTime");
	kRecoveryTime = GetGlobalVariables()->GetValue<float>(className, "kRecoveryTime");
	weaponStartAngle = GetGlobalVariables()->GetValue<float>(className, "weaponStartAngle");
	weaponChargeTargetAngle = GetGlobalVariables()->GetValue<float>(className, "weaponChargeTargetAngle");
	weaponAttackTargetAngle = GetGlobalVariables()->GetValue<float>(className, "weaponAttackTargetAngle");
	weaponRecoveryTargetAngle = GetGlobalVariables()->GetValue<float>(className, "weaponRecoveryTargetAngle");
	kWeaponLeftHandGrip = GetGlobalVariables()->GetValue<Vector3>(className, "kWeaponLeftHandGrip");
	kWeaponRightHandGrip = GetGlobalVariables()->GetValue<Vector3>(className, "kWeaponRightHandGrip");
	kAttackSeVolume = GetGlobalVariables()->GetValue<float>(className, "kAttackSeVolume");
	kJumpSeVolume = GetGlobalVariables()->GetValue<float>(className, "kJumpSeVolume");
	kDamageSeVolume = GetGlobalVariables()->GetValue<float>(className, "kDamageSeVolume");
	kDeathSeVolume = GetGlobalVariables()->GetValue<float>(className, "kDeathSeVolume");
}


//====================================================
//ビヘイビアの関数
//====================================================

//==============Root(基本行動)==============
void  Player::BehaviorRootInitialize() {
	InitializeFloatingGimmick();
}

void Player::BehaviorRootUpdate() {
	if (isInputEnabled_) {
		Move();
	}

	UpdateFloatingGimmick();

	if (isInputEnabled_ && (IsPadTrigger(PadButton::A) || IsKeyTrigger(DIK_SPACE) || IsKeyTrigger(DIK_J))) {
		behaviorRequest_ = Behavior::kAttack;
	}

}

//==============Attack(攻撃)==============
void  Player::BehaviorAttackInitialize() {
	attackPhaseTimer_ = 0.0f;
	attackPhase_ = AttacPhase::kCharge;

}

void Player::BehaviorAttackUpdate() {
	attackPhaseTimer_ += GetDeltaTime();
	switch (attackPhase_) {
		case Player::AttacPhase::kCharge:
		{
			float t = attackPhaseTimer_ / kChargeTime;
			t = std::clamp(t, 0.0f, 1.0f);

			const float weaponAngle = std::lerp(weaponStartAngle, weaponChargeTargetAngle, t);
			const Quaternion weaponBaseRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 0.0f, 1.0f), -0.5f * std::numbers::pi_v<float>);
			const Quaternion weaponSwingRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), weaponAngle * std::numbers::pi_v<float>);
			weaponLocalTransform_.rotation = weaponSwingRotation * weaponBaseRotation;
			UpdateHandsForWeapon();

			if (attackPhaseTimer_ >= kChargeTime) {
				attackPhaseTimer_ = 0.0f;
				attackPhase_ = AttacPhase::kAttack;
				SoundPlay(*attackSe_, kAttackSeVolume, false);
			}

		}

		break;
		case Player::AttacPhase::kAttack:
		{
			float t = attackPhaseTimer_ / kAttackTime;
			t = std::clamp(t, 0.0f, 1.0f);

			const float weaponAngle = std::lerp(weaponChargeTargetAngle, weaponAttackTargetAngle, t);
			const Quaternion weaponBaseRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 0.0f, 1.0f), -0.5f * std::numbers::pi_v<float>);
			const Quaternion weaponSwingRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), weaponAngle * std::numbers::pi_v<float>);
			weaponLocalTransform_.rotation = weaponSwingRotation * weaponBaseRotation;
			UpdateHandsForWeapon();


			Vector3 forward = QuaternionMath::RotateVector(localTransform_.rotation, Vector3(0.0f, 0.0f, 1.0f));

			float moveDistance = 10.0f * GetDeltaTime();

			localTransform_.translate += forward * moveDistance;

			if (attackPhaseTimer_ >= kAttackTime) {
				attackPhaseTimer_ = 0.0f;
				attackPhase_ = AttacPhase::kRecovery;

			}

		}

		break;
		case Player::AttacPhase::kRecovery:
		{
			float t = attackPhaseTimer_ / kRecoveryTime;
			t = std::clamp(t, 0.0f, 1.0f);

			const float weaponAngle = std::lerp(weaponAttackTargetAngle, weaponRecoveryTargetAngle, t);
			const Quaternion weaponBaseRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 0.0f, 1.0f), -0.5f * std::numbers::pi_v<float>);
			const Quaternion weaponSwingRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), weaponAngle * std::numbers::pi_v<float>);
			weaponLocalTransform_.rotation = weaponSwingRotation * weaponBaseRotation;
			UpdateHandsForWeapon();

			if (attackPhaseTimer_ >= kRecoveryTime) {
				behaviorRequest_ = Behavior::kRoot;
			}


		}

		break;
		default:
		behaviorRequest_ = Behavior::kRoot;
		break;
	}

}

//==============Hit(被弾)==============
void Player::BehaviorHitInitialize() {
	hitStateTimer_ = 0.0f;
	hitPlayerModelBaseTransform_ = playerModelLocalTransform_;
	hitLeftHandBaseTransform_ = leftHandLocalTransform_;
	hitRightHandBaseTransform_ = rightHandLocalTransform_;
}

void Player::BehaviorHitUpdate() {
	hitStateTimer_ += GetDeltaTime();
	const float t = std::clamp(hitStateTimer_ / (std::max)(kHitStateTime, 0.01f), 0.0f, 1.0f);
	const float reaction = std::sin(t * std::numbers::pi_v<float>);
	const Quaternion tilt = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), -kHitTiltAngle * reaction);
	const float bodyScale = 1.0f - kHitSquashScale * reaction;

	// 一体化した本体とのけぞる手を同じ方向へ傾ける。
	playerModelLocalTransform_ = hitPlayerModelBaseTransform_;
	playerModelLocalTransform_.scale = hitPlayerModelBaseTransform_.scale * bodyScale;
	playerModelLocalTransform_.rotation = tilt * hitPlayerModelBaseTransform_.rotation;
	playerModelLocalTransform_.translate.y -= 0.06f * reaction;

	leftHandLocalTransform_ = hitLeftHandBaseTransform_;
	rightHandLocalTransform_ = hitRightHandBaseTransform_;
	leftHandLocalTransform_.rotation = tilt * hitLeftHandBaseTransform_.rotation;
	rightHandLocalTransform_.rotation = tilt * hitRightHandBaseTransform_.rotation;
	leftHandLocalTransform_.translate.y += 0.04f * reaction;
	rightHandLocalTransform_.translate.y += 0.04f * reaction;

	if (hitStateTimer_ >= kHitStateTime) {
		RestoreHitMotion();
		behaviorRequest_ = Behavior::kRoot;
	}

}

//==============Dead(死亡)==============
void Player::BehaviorDeadInitialize() {
	attackCollider_.SetEnabled(false);
	deathStateTimer_ = 0.0f;
	isDeathMotionFinished_ = false;
	deathBaseTransform_ = localTransform_;
}

void Player::BehaviorDeadUpdate() {
	deathStateTimer_ += GetDeltaTime();
	const float spinProgress = std::clamp(deathStateTimer_ / (std::max)(kDeathSpinTime, 0.01f), 0.0f, 1.0f);
	const float fallTime = std::clamp((deathStateTimer_ - kDeathSpinTime) / (std::max)(kDeathFallTime, 0.01f), 0.0f, 1.0f);
	const float fallProgress = Easing(deathFallEasing_, fallTime);

	// くるっと一回転してから、横へばたんと倒れ込む。
	const Quaternion spinRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), kDeathSpinAngle * spinProgress);
	const Quaternion fallRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 0.0f, 1.0f), -0.5f * std::numbers::pi_v<float> * fallProgress);
	localTransform_ = deathBaseTransform_;
	localTransform_.rotation = fallRotation * spinRotation * deathBaseTransform_.rotation;
	localTransform_.translate.y -= 0.26f * fallProgress;

	if (fallTime >= 1.0f) {
		isDeathMotionFinished_ = true;
		if (isDeathMotionPreview_) {
			localTransform_ = deathBaseTransform_;
			isDeathMotionPreview_ = false;
			behaviorRequest_ = Behavior::kRoot;
		}

	}

}

void Player::RestoreHitMotion() {
	playerModelLocalTransform_ = hitPlayerModelBaseTransform_;
	leftHandLocalTransform_ = hitLeftHandBaseTransform_;
	rightHandLocalTransform_ = hitRightHandBaseTransform_;
}

//====================================================
//更新の内部関数
//====================================================

void Player::InitializeFloatingGimmick() {
	floatingParameter_ = 0.0f;
}

void Player::Move() {
	Vector3 move;
	Vector2 moveInput = {};

	// パッド入力。キーボード入力と同時に使った場合は加算する。
	if (IsPadConnected()) {
		moveInput += GetLeftStick();
	}

	// キーボード入力: WASD。
	if (IsKeyPress(DIK_A)) { moveInput.x -= 1.0f; }

	if (IsKeyPress(DIK_D)) { moveInput.x += 1.0f; }

	if (IsKeyPress(DIK_W)) { moveInput.y += 1.0f; }

	if (IsKeyPress(DIK_S)) { moveInput.y -= 1.0f; }

	if (Vector3Math::Length(Vector3(moveInput.x, 0.0f, moveInput.y)) > kMovingDeadZone) {
		Vector3 forward = QuaternionMath::RotateVector(cameraTransform_->rotation, Vector3(0.0f, 0.0f, 1.0f));
		forward.y = 0.0f;
		forward = Vector3Math::Normalize(forward);

		Vector3 right = QuaternionMath::RotateVector(cameraTransform_->rotation, Vector3(1.0f, 0.0f, 0.0f));

		right.y = 0.0f;
		right = Vector3Math::Normalize(right);

		move = forward * moveInput.y + right * moveInput.x;
		move = Vector3Math::Normalize(move);

		localTransform_.translate += move * kCharacterSpeed * moveSpeedMultiplier_ * GetDeltaTime();
		isMoving_ = true;
	}

	if (Vector3Math::Length(move) > 0.0f) {
		Vector3 direction = Vector3Math::Normalize(move);
		lastMoveDirection_ = direction;
		Quaternion targetRotation = QuaternionMath::LookRotation(direction, Vector3(0.0f, 1.0f, 0.0f));
		LookRotate(targetRotation);
	}

}


void Player::UpdateFloatingGimmick() {
	floatingParameter_ += (2.0f * std::numbers::pi_v<float>) * GetDeltaTime() / kFloatingCycle;
	floatingParameter_ = std::fmod(floatingParameter_, 2.0f * std::numbers::pi_v<float>);

	const float floatOffset = std::sin(floatingParameter_) * kFloatingAmplitude;
	playerModelLocalTransform_.translate.y = floatOffset;
	leftHandLocalTransform_.translate = kLeftHandIdlePosition + Vector3(0.0f, floatOffset, 0.0f);
	rightHandLocalTransform_.translate = kRightHandIdlePosition + Vector3(0.0f, floatOffset, 0.0f);

	// OBJ読み込み時にXだけ反転するため、書き出し後のY-up/Z-forwardはそのまま使用する。
	leftHandLocalTransform_.rotation = QuaternionMath::AxisAngle(
		Vector3(0.0f, 1.0f, 0.0f), std::numbers::pi_v<float> + kHandIdleYawAngle);
	rightHandLocalTransform_.rotation = QuaternionMath::AxisAngle(
		Vector3(0.0f, 1.0f, 0.0f), std::numbers::pi_v<float> - kHandIdleYawAngle);
}

void Player::UpdateHandsForWeapon() {
	// 武器モデルのローカルY軸上に握り位置を置き、横振りの回転へ直接追従させる。
	leftHandLocalTransform_.translate = weaponLocalTransform_.translate + QuaternionMath::RotateVector(weaponLocalTransform_.rotation, kWeaponLeftHandGrip);
	rightHandLocalTransform_.translate = weaponLocalTransform_.translate + QuaternionMath::RotateVector(weaponLocalTransform_.rotation, kWeaponRightHandGrip);

	const Quaternion leftGripRotation = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), -0.5f * std::numbers::pi_v<float>);
	const Quaternion rightGripRotation = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), 0.5f * std::numbers::pi_v<float>);
	leftHandLocalTransform_.rotation = weaponLocalTransform_.rotation * leftGripRotation;
	rightHandLocalTransform_.rotation = weaponLocalTransform_.rotation * rightGripRotation;
}

// ============================================================
// 上下移動と圧迫処理
// ============================================================

void Player::UpdateVerticalMovement() {
	if (isInputEnabled_ && isGrounded_ && (IsKeyTrigger(DIK_LSHIFT) || IsPadTrigger(PadButton::B))) {
		velocity_.y = kJumpSpeed;
		isGrounded_ = false;
		SoundPlay(*jumpSe_, kJumpSeVolume, false);
	}

	velocity_.y += kGravity * GetDeltaTime();
	localTransform_.translate.y += velocity_.y * GetDeltaTime();

	if (localTransform_.translate.y <= kColliderRadius) {
		localTransform_.translate.y = kColliderRadius;
		velocity_.y = 0.0f;
		isGrounded_ = true;
	} else {
		isGrounded_ = false;
	}

}

void Player::UpdateAttackCollider() {
	const Vector3 weaponPoint = QuaternionMath::RotateVector(weaponLocalTransform_.rotation, kAttackColliderWeaponPoint);
	attackCollider_.SetOffset(weaponPoint);
	attackCollider_.SetEnabled(behavior_ == Behavior::kAttack && attackPhase_ == AttacPhase::kAttack);
}

bool Player::TryPushOutSideways(const CollisionInfo& collisionInfo) {
	if (collisionInfo.other->GetShapeType() != CollisionShapeType::Cylinder) {
		return false;
	}

	const Cylinder otherCylinder = collisionInfo.other->GetWorldCylinder();
	Vector3 difference = localTransform_.translate - otherCylinder.center;
	difference.y = 0.0f;
	float distance = Vector3Math::Length(difference);
	Vector3 direction = distance > 0.0001f ? difference / distance : lastMoveDirection_;
	direction.y = 0.0f;
	direction = Vector3Math::NormalizeWithFallback(direction, { 1.0f, 0.0f, 0.0f });

	const float targetDistance = otherCylinder.radius + kColliderRadius + 0.001f;
	const float moveDistance = (std::max)(0.0f, targetDistance - distance);
	localTransform_.translate += direction * moveDistance;
	return true;
}



//====================================================
//汎用処理など差し込み関数
//====================================================

void Player::ImGuiSetting() {
#ifdef USE_IMGUI
	ImGui::Begin("PlayerSetting");
	ImGui::Text("移動: WASD / 攻撃: Space");
	ImGui::Text("HP: %d / %d", health_, kMaxHealth);
	ImGui::Text("無敵残り時間: %.2f", invincibleTimer_);

	if (ImGui::CollapsingHeader("基本移動", ImGuiTreeNodeFlags_DefaultOpen)) {
		bool changed = ImGui::DragFloat("地形判定半径", &kColliderRadius, 0.01f);
		changed = ImGui::DragFloat("被弾判定半径", &kHitColliderRadius, 0.01f) || changed;
		changed = ImGui::DragFloat("被弾判定の高さ", &kHitColliderOffsetY, 0.01f) || changed;
		changed = ImGui::DragFloat("移動速度", &kCharacterSpeed, 0.01f) || changed;
		changed = ImGui::DragFloat("ジャンプ速度", &kJumpSpeed, 0.1f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kColliderRadius", kColliderRadius);
			GetGlobalVariables()->SetValue(className, "kHitColliderRadius", kHitColliderRadius);
			GetGlobalVariables()->SetValue(className, "kHitColliderOffsetY", kHitColliderOffsetY);
			GetGlobalVariables()->SetValue(className, "kCharacterSpeed", kCharacterSpeed);
			GetGlobalVariables()->SetValue(className, "kJumpSpeed", kJumpSpeed);
		}

	}

	if (ImGui::CollapsingHeader("浮遊モーション")) {
		bool changed = ImGui::DragFloat("浮遊周期", &kFloatingCycle, 0.01f);
		changed = ImGui::DragFloat("全体の上下幅", &kFloatingAmplitude, 0.01f) || changed;
		changed = ImGui::DragFloat("待機中の手の外向きYaw", &kHandIdleYawAngle, 0.01f) || changed;
		changed = ImGui::DragFloat3("左手の待機位置", &kLeftHandIdlePosition.x, 0.01f) || changed;
		changed = ImGui::DragFloat3("右手の待機位置", &kRightHandIdlePosition.x, 0.01f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kFloatingCycle", kFloatingCycle);
			GetGlobalVariables()->SetValue(className, "kFloatingAmplitude", kFloatingAmplitude);
			GetGlobalVariables()->SetValue(className, "kHandIdleYawAngle", kHandIdleYawAngle);
			GetGlobalVariables()->SetValue(className, "kLeftHandIdlePosition", kLeftHandIdlePosition);
			GetGlobalVariables()->SetValue(className, "kRightHandIdlePosition", kRightHandIdlePosition);
		}

	}

	if (ImGui::CollapsingHeader("サウンド", ImGuiTreeNodeFlags_DefaultOpen)) {
		bool changed = ImGui::DragFloat("攻撃", &kAttackSeVolume, 0.01f);
		changed = ImGui::DragFloat("ジャンプ", &kJumpSeVolume, 0.01f) || changed;
		changed = ImGui::DragFloat("被弾", &kDamageSeVolume, 0.01f) || changed;
		changed = ImGui::DragFloat("死亡", &kDeathSeVolume, 0.01f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kAttackSeVolume", kAttackSeVolume);
			GetGlobalVariables()->SetValue(className, "kJumpSeVolume", kJumpSeVolume);
			GetGlobalVariables()->SetValue(className, "kDamageSeVolume", kDamageSeVolume);
			GetGlobalVariables()->SetValue(className, "kDeathSeVolume", kDeathSeVolume);
		}

	}

	if (ImGui::CollapsingHeader("体力・被弾")) {
		bool changed = ImGui::DragInt("最大HP（次回初期化時）", &kMaxHealth, 1.0f);
		changed = ImGui::DragFloat("無敵時間", &kInvincibleTime, 0.01f) || changed;
		changed = ImGui::DragFloat("無敵点滅の周期", &kInvincibleBlinkCycle, 0.01f) || changed;
		changed = ImGui::DragFloat("被弾時間", &kHitStateTime, 0.01f) || changed;
		changed = ImGui::DragFloat("被弾の傾き", &kHitTiltAngle, 0.01f) || changed;
		changed = ImGui::DragFloat("被弾のつぶれ", &kHitSquashScale, 0.01f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kMaxHealth", kMaxHealth);
			GetGlobalVariables()->SetValue(className, "kInvincibleTime", kInvincibleTime);
			GetGlobalVariables()->SetValue(className, "kInvincibleBlinkCycle", kInvincibleBlinkCycle);
			GetGlobalVariables()->SetValue(className, "kHitStateTime", kHitStateTime);
			GetGlobalVariables()->SetValue(className, "kHitTiltAngle", kHitTiltAngle);
			GetGlobalVariables()->SetValue(className, "kHitSquashScale", kHitSquashScale);
		}

	}

	if (ImGui::CollapsingHeader("死亡モーション")) {
		bool changed = ImGui::DragFloat("回転時間", &kDeathSpinTime, 0.01f);
		changed = ImGui::DragFloat("倒れ込み時間", &kDeathFallTime, 0.01f) || changed;
		changed = ImGui::DragFloat("回転角度", &kDeathSpinAngle, 0.01f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kDeathSpinTime", kDeathSpinTime);
			GetGlobalVariables()->SetValue(className, "kDeathFallTime", kDeathFallTime);
			GetGlobalVariables()->SetValue(className, "kDeathSpinAngle", kDeathSpinAngle);
		}

		ImGuiUtility::EditEasing(deathFallEasing_, "倒れ込みイージング");
		if (ImGui::Button("死亡モーション再生")) {
			StartDeathMotionPreview();
		}

	}

	if (ImGui::CollapsingHeader("攻撃タイミング", ImGuiTreeNodeFlags_DefaultOpen)) {
		bool changed = ImGui::DragFloat("溜め時間", &kChargeTime, 0.01f);
		changed = ImGui::DragFloat("振り時間", &kAttackTime, 0.01f) || changed;
		changed = ImGui::DragFloat("硬直時間", &kRecoveryTime, 0.01f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kChargeTime", kChargeTime);
			GetGlobalVariables()->SetValue(className, "kAttackTime", kAttackTime);
			GetGlobalVariables()->SetValue(className, "kRecoveryTime", kRecoveryTime);
		}

	}

	if (ImGui::CollapsingHeader("攻撃の角度")) {
		bool changed = ImGui::DragFloat("武器: 開始", &weaponStartAngle, 0.01f);
		changed = ImGui::DragFloat("武器: 溜め", &weaponChargeTargetAngle, 0.01f) || changed;
		changed = ImGui::DragFloat("武器: 振り", &weaponAttackTargetAngle, 0.01f) || changed;
		changed = ImGui::DragFloat("武器: 戻り", &weaponRecoveryTargetAngle, 0.01f) || changed;
		changed = ImGui::DragFloat3("武器上の左手位置", &kWeaponLeftHandGrip.x, 0.01f) || changed;
		changed = ImGui::DragFloat3("武器上の右手位置", &kWeaponRightHandGrip.x, 0.01f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "weaponStartAngle", weaponStartAngle);
			GetGlobalVariables()->SetValue(className, "weaponChargeTargetAngle", weaponChargeTargetAngle);
			GetGlobalVariables()->SetValue(className, "weaponAttackTargetAngle", weaponAttackTargetAngle);
			GetGlobalVariables()->SetValue(className, "weaponRecoveryTargetAngle", weaponRecoveryTargetAngle);
			GetGlobalVariables()->SetValue(className, "kWeaponLeftHandGrip", kWeaponLeftHandGrip);
			GetGlobalVariables()->SetValue(className, "kWeaponRightHandGrip", kWeaponRightHandGrip);
		}

	}

	if (ImGui::CollapsingHeader("モデル配置")) {
		ImGuiUtility::EditTransform(localTransform_, rotatedEdit_, "Base", 0.1f);
		ImGuiUtility::EditTransform(playerModelLocalTransform_, playerModelRotatedEdit_, "Player", 0.001f);
	}

	ImGui::End();
#endif // USE_IMGUI
}

void Player::UpdateExternalKnockback() {
	// 外部ノックバックは横・縦を同じ速度ベクトルとして扱い、放物線の途中で別の押し出しを混ぜない。
	knockbackVelocity_.y += kGravity * GetDeltaTime();
	localTransform_.translate += knockbackVelocity_ * GetDeltaTime();

	const float damping = (std::max)(0.0f, 1.0f - kKnockbackDamping * GetDeltaTime());
	knockbackVelocity_ *= damping;
	if (localTransform_.translate.y > kColliderRadius) {
		isGrounded_ = false;
		return;
	}

	localTransform_.translate.y = kColliderRadius;
	knockbackVelocity_.y = 0.0f;
	isGrounded_ = true;
	const Vector3 horizontalVelocity = { knockbackVelocity_.x, 0.0f, knockbackVelocity_.z };
	if (Vector3Math::LengthSq(horizontalVelocity) <= 0.01f) {
		knockbackVelocity_ = {};
		isExternalKnockbackActive_ = false;
	}

}

void Player::UpdateInvincibleBlink() {
	const bool isBlinkOff = IsInvincible() && std::fmod(invincibleTimer_, kInvincibleBlinkCycle) < kInvincibleBlinkCycle * 0.5f;
	const float brightness = isBlinkOff ? kInvincibleBlinkBrightness : 1.0f;

	for (const auto& model : models_) {
		const std::vector<Vector4>& baseColors = modelBaseColors_.at(model.first);
		for (size_t i = 0; i < model.second->subMeshes_.size(); ++i) {
			const Vector4& baseColor = baseColors[i];
			model.second->subMeshes_[i].material.color = { baseColor.x * brightness, baseColor.y * brightness, baseColor.z * brightness, baseColor.w };
		}

	}

}

void Player::LookRotate(const Quaternion& targetRotation) {
	const float rotateSpeed = kRotateSpeed * std::numbers::pi_v<float>;
	localTransform_.rotation = QuaternionMath::RotateTowards(localTransform_.rotation, targetRotation, rotateSpeed * GetDeltaTime());
}
