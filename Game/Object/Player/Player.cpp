#include "Player.h"
#include "Game/Object/Boss/Boss.h"
#include "Game/Object/Projectile/ShockWave.h"
#include <algorithm>

using namespace NemoEngine;

//====================================================
//初期化:更新:描画
//====================================================

void Player::Initialize(const std::map<std::string, Model*>& models) {
	ApplyGlobalVariables();
	health_ = kMaxHealth;
	invincibleTimer_ = 0.0f;
	hitStateTimer_ = 0.0f;
	deathStateTimer_ = 0.0f;
	isDead_ = false;
	isDeathMotionFinished_ = false;

	collider_.SetOwner(this);
	collider_.SetShape(std::make_unique<SphereShape>(kColliderRadius));
	collider_.SetLayer(CollisionLayer_Player);
	collider_.SetMask(~(CollisionLayer_Player));

	attackCollider_.SetOwner(this);
	attackCollider_.SetShape(std::make_unique<SphereShape>(kAttackColliderRadius));
	attackCollider_.SetOffset(kAttackColliderWeaponPoint);
	attackCollider_.SetLayer(CollisionLayer_PlayerAttack);
	attackCollider_.SetMask(CollisionLayer_BossBody);
	attackCollider_.SetEnabled(false);


	bodyParent_.Initialize(&worldTransform_);
	models_[bodyName] = models.at(bodyName);
	modelTransforms_[bodyName];

	headParent_.Initialize(&worldTransform_);
	models_[headName] = models.at(headName);
	modelTransforms_[headName];

	arm_LParent_.Initialize(&worldTransform_);
	models_[arm_LName] = models.at(arm_LName);
	modelTransforms_[arm_LName];

	arm_RParent_.Initialize(&worldTransform_);
	models_[arm_RName] = models.at(arm_RName);
	modelTransforms_[arm_RName];

	weaponParent_.Initialize(&worldTransform_);
	models_[weaponName] = models.at(weaponName);
	modelTransforms_[weaponName];

	for (const auto& model : models_) {
		std::vector<Vector4>& baseColors = modelBaseColors_[model.first];
		for (const SubMesh& subMesh : model.second->subMeshes_) {
			baseColors.push_back(subMesh.material.color);
		}
	}
}

void Player::Update() {
	ImGuiSetting();
	collider_.SetSphereRadius(kColliderRadius);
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
		UpdateVerticalMovement();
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
		isDead_ = true;
		isDeathMotionFinished_ = false;
		behaviorRequest_ = Behavior::kDead;
	} else {
		behaviorRequest_ = Behavior::kHit;
	}

	return true;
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
	modelTransforms_[bodyName] = bodyParent_.EvaluateParentTransform() * bodyLocalTransform_;
	modelTransforms_[headName] = headParent_.EvaluateParentTransform() * headLocalTransform_;
	modelTransforms_[arm_LName] = arm_LParent_.EvaluateParentTransform() * arm_LLocalTransform_;
	modelTransforms_[arm_RName] = arm_RParent_.EvaluateParentTransform() * arm_RLocalTransform_;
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
			Vector3 attackDirection = QuaternionMath::RotateVector(localTransform_.rotation, Vector3{ 0.0f, 0.0f, 1.0f });
			attackDirection.y = 0.0f;
			boss->HitByAttack(collisionInfo, attackDirection);
		}
		return;
	}
	if (collisionInfo.other->GetLayer() == CollisionLayer_BossShockWave) {
		if (!isGrounded_) {
			return;
		}
		auto* shockWave = dynamic_cast<ShockWave*>(collisionInfo.other->GetOwner());
		if (shockWave) {
			TakeDamage(shockWave->GetDamage());
		}
		return;
	}
	if (collisionInfo.other->GetLayer() == CollisionLayer_BossAttack) {
		auto* boss = dynamic_cast<Boss*>(collisionInfo.other->GetOwner());
		if (boss) {
			TakeDamage(boss->GetFistDamage());
		}
		return;
	}

	if (collisionInfo.other->GetLayer() != CollisionLayer_BossBody) {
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
	GetGlobalVariables()->AddItem(className, "kCharacterSpeed", kCharacterSpeed);
	GetGlobalVariables()->AddItem(className, "kFloatingCycle", kFloatingCycle);
	GetGlobalVariables()->AddItem(className, "kArmAngle", kArmAngle);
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
	GetGlobalVariables()->AddItem(className, "startAngle", startAngle);
	GetGlobalVariables()->AddItem(className, "chargeTargetAngle", chargeTargetAngle);
	GetGlobalVariables()->AddItem(className, "attackTargetAngle", attackTargetAngle);
	GetGlobalVariables()->AddItem(className, "recoveryTargetAngle", recoveryTargetAngle);
	GetGlobalVariables()->AddItem(className, "weaponStartAngle", weaponStartAngle);
	GetGlobalVariables()->AddItem(className, "weaponChargeTargetAngle", weaponChargeTargetAngle);
	GetGlobalVariables()->AddItem(className, "weaponAttackTargetAngle", weaponAttackTargetAngle);
	GetGlobalVariables()->AddItem(className, "weaponRecoveryTargetAngle", weaponRecoveryTargetAngle);
}

void Player::ApplyGlobalVariables() {
	kColliderRadius = GetGlobalVariables()->GetValue<float>(className, "kColliderRadius");
	kCharacterSpeed = GetGlobalVariables()->GetValue<float>(className, "kCharacterSpeed");
	kFloatingCycle = GetGlobalVariables()->GetValue<float>(className, "kFloatingCycle");
	kArmAngle = GetGlobalVariables()->GetValue<float>(className, "kArmAngle");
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
	startAngle = GetGlobalVariables()->GetValue<float>(className, "startAngle");
	chargeTargetAngle = GetGlobalVariables()->GetValue<float>(className, "chargeTargetAngle");
	attackTargetAngle = GetGlobalVariables()->GetValue<float>(className, "attackTargetAngle");
	recoveryTargetAngle = GetGlobalVariables()->GetValue<float>(className, "recoveryTargetAngle");
	weaponStartAngle = GetGlobalVariables()->GetValue<float>(className, "weaponStartAngle");
	weaponChargeTargetAngle = GetGlobalVariables()->GetValue<float>(className, "weaponChargeTargetAngle");
	weaponAttackTargetAngle = GetGlobalVariables()->GetValue<float>(className, "weaponAttackTargetAngle");
	weaponRecoveryTargetAngle = GetGlobalVariables()->GetValue<float>(className, "weaponRecoveryTargetAngle");
}


//====================================================
//ビヘイビアの関数
//====================================================

//==============Root(基本行動)==============
void  Player::BehaviorRootInitialize() {
	InitializeFloatingGimmick();
}

void Player::BehaviorRootUpdate() {
	Move();
	UpdateFloatingGimmick();

	if (IsPadTrigger(PadButton::A) || IsKeyTrigger(DIK_SPACE)) {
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

			float currentAngle_ = std::lerp(startAngle, chargeTargetAngle, t);
			Quaternion rotation = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), currentAngle_ * std::numbers::pi_v<float>);
			const float weaponAngle = std::lerp(weaponStartAngle, weaponChargeTargetAngle, t);
			const Quaternion weaponBaseRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 0.0f, 1.0f), -0.5f * std::numbers::pi_v<float>);
			const Quaternion weaponSwingRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), weaponAngle * std::numbers::pi_v<float>);
			Quaternion weaponRotation = weaponSwingRotation * weaponBaseRotation;
			Quaternion offset = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), std::numbers::pi_v<float> *1.0f);
			weaponLocalTransform_.rotation = weaponRotation;
			arm_LLocalTransform_.rotation = rotation * offset;
			arm_RLocalTransform_.rotation = rotation * offset;

			if (attackPhaseTimer_ >= kChargeTime) {
				attackPhaseTimer_ = 0.0f;
				attackPhase_ = AttacPhase::kAttack;
			}

		}
		break;
		case Player::AttacPhase::kAttack:
		{
			float t = attackPhaseTimer_ / kAttackTime;
			t = std::clamp(t, 0.0f, 1.0f);

			float currentAngle_ = std::lerp(chargeTargetAngle, attackTargetAngle, t);
			Quaternion rotation = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), currentAngle_ * std::numbers::pi_v<float>);
			const float weaponAngle = std::lerp(weaponChargeTargetAngle, weaponAttackTargetAngle, t);
			const Quaternion weaponBaseRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 0.0f, 1.0f), -0.5f * std::numbers::pi_v<float>);
			const Quaternion weaponSwingRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), weaponAngle * std::numbers::pi_v<float>);
			Quaternion weaponRotation = weaponSwingRotation * weaponBaseRotation;
			Quaternion offset = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), std::numbers::pi_v<float> *1.0f);
			weaponLocalTransform_.rotation = weaponRotation;
			arm_LLocalTransform_.rotation = rotation * offset;
			arm_RLocalTransform_.rotation = rotation * offset;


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

			float currentAngle_ = std::lerp(attackTargetAngle, recoveryTargetAngle, t);
			Quaternion rotation = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), currentAngle_ * std::numbers::pi_v<float>);
			const float weaponAngle = std::lerp(weaponAttackTargetAngle, weaponRecoveryTargetAngle, t);
			const Quaternion weaponBaseRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 0.0f, 1.0f), -0.5f * std::numbers::pi_v<float>);
			const Quaternion weaponSwingRotation = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), weaponAngle * std::numbers::pi_v<float>);
			Quaternion weaponRotation = weaponSwingRotation * weaponBaseRotation;
			Quaternion offset = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), std::numbers::pi_v<float> *1.0f);
			weaponLocalTransform_.rotation = weaponRotation;
			arm_LLocalTransform_.rotation = rotation * offset;
			arm_RLocalTransform_.rotation = rotation * offset;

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
	hitBodyBaseTransform_ = bodyLocalTransform_;
	hitHeadBaseTransform_ = headLocalTransform_;
	hitArmLBaseTransform_ = arm_LLocalTransform_;
	hitArmRBaseTransform_ = arm_RLocalTransform_;
}

void Player::BehaviorHitUpdate() {
	hitStateTimer_ += GetDeltaTime();
	const float t = std::clamp(hitStateTimer_ / (std::max)(kHitStateTime, 0.01f), 0.0f, 1.0f);
	const float reaction = std::sin(t * std::numbers::pi_v<float>);
	const Quaternion tilt = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), -kHitTiltAngle * reaction);
	const float bodyScale = 1.0f - kHitSquashScale * reaction;

	// 現在の仮モデルでも確認できる簡易被弾。最終モデルの専用モーションへ差し替える前提。
	bodyLocalTransform_ = hitBodyBaseTransform_;
	bodyLocalTransform_.scale = hitBodyBaseTransform_.scale * bodyScale;
	bodyLocalTransform_.rotation = tilt * hitBodyBaseTransform_.rotation;
	bodyLocalTransform_.translate.y -= 0.06f * reaction;

	headLocalTransform_ = hitHeadBaseTransform_;
	headLocalTransform_.rotation = tilt * hitHeadBaseTransform_.rotation;
	headLocalTransform_.translate.y += 0.05f * reaction;

	arm_LLocalTransform_ = hitArmLBaseTransform_;
	arm_RLocalTransform_ = hitArmRBaseTransform_;
	arm_LLocalTransform_.rotation = tilt * hitArmLBaseTransform_.rotation;
	arm_RLocalTransform_.rotation = tilt * hitArmRBaseTransform_.rotation;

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
	bodyLocalTransform_ = hitBodyBaseTransform_;
	headLocalTransform_ = hitHeadBaseTransform_;
	arm_LLocalTransform_ = hitArmLBaseTransform_;
	arm_RLocalTransform_ = hitArmRBaseTransform_;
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

		localTransform_.translate += move * kCharacterSpeed * GetDeltaTime();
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

	float angle = std::sin(floatingParameter_) * kArmAngle;
	arm_LLocalTransform_.rotation = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), angle);
	arm_RLocalTransform_.rotation = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), angle);
}

// ============================================================
// 上下移動と圧迫処理
// ============================================================

void Player::UpdateVerticalMovement() {
	if (isGrounded_ && (IsKeyTrigger(DIK_LSHIFT) || IsPadTrigger(PadButton::B))) {
		velocity_.y = kJumpSpeed;
		isGrounded_ = false;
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
	if (Vector3Math::LengthSq(direction) <= 0.0001f) {
		direction = { 1.0f, 0.0f, 0.0f };
	}
	direction = Vector3Math::Normalize(direction);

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
		const bool changed =
			ImGui::DragFloat("当たり判定半径", &kColliderRadius, 0.01f, 0.1f, 3.0f) |
			ImGui::DragFloat("移動速度", &kCharacterSpeed, 0.01f, 0.0f, 3.0f) |
			ImGui::DragFloat("ジャンプ速度", &kJumpSpeed, 0.1f, 0.0f, 30.0f);
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kColliderRadius", kColliderRadius);
			GetGlobalVariables()->SetValue(className, "kCharacterSpeed", kCharacterSpeed);
			GetGlobalVariables()->SetValue(className, "kJumpSpeed", kJumpSpeed);
		}
	}

	if (ImGui::CollapsingHeader("浮遊モーション")) {
		const bool changed =
			ImGui::DragFloat("浮遊周期", &kFloatingCycle, 0.01f, 0.05f, 5.0f) |
			ImGui::DragFloat("腕の振れ幅", &kArmAngle, 0.01f, 0.0f, 3.14f);
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kFloatingCycle", kFloatingCycle);
			GetGlobalVariables()->SetValue(className, "kArmAngle", kArmAngle);
		}
	}

	if (ImGui::CollapsingHeader("体力・被弾")) {
		const bool changed =
			ImGui::DragInt("最大HP（次回初期化時）", &kMaxHealth, 1.0f, 1, 999) |
			ImGui::DragFloat("無敵時間", &kInvincibleTime, 0.01f, 0.0f, 3.0f) |
			ImGui::DragFloat("無敵点滅の周期", &kInvincibleBlinkCycle, 0.01f, 0.02f, 1.0f) |
			ImGui::DragFloat("被弾時間", &kHitStateTime, 0.01f, 0.01f, 2.0f) |
			ImGui::DragFloat("被弾の傾き", &kHitTiltAngle, 0.01f, 0.0f, 3.14f) |
			ImGui::DragFloat("被弾のつぶれ", &kHitSquashScale, 0.01f, 0.0f, 0.9f);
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
		const bool changed =
			ImGui::DragFloat("回転時間", &kDeathSpinTime, 0.01f, 0.01f, 3.0f) |
			ImGui::DragFloat("倒れ込み時間", &kDeathFallTime, 0.01f, 0.01f, 3.0f) |
			ImGui::DragFloat("回転角度", &kDeathSpinAngle, 0.01f, 0.0f, 6.28f);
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
		const bool changed =
			ImGui::DragFloat("溜め時間", &kChargeTime, 0.01f, 0.01f, 3.0f) |
			ImGui::DragFloat("振り時間", &kAttackTime, 0.01f, 0.01f, 3.0f) |
			ImGui::DragFloat("硬直時間", &kRecoveryTime, 0.01f, 0.01f, 3.0f);
		if (changed) {
			GetGlobalVariables()->SetValue(className, "kChargeTime", kChargeTime);
			GetGlobalVariables()->SetValue(className, "kAttackTime", kAttackTime);
			GetGlobalVariables()->SetValue(className, "kRecoveryTime", kRecoveryTime);
		}
	}

	if (ImGui::CollapsingHeader("攻撃の角度")) {
		const bool changed =
			ImGui::DragFloat("体: 開始", &startAngle, 0.01f, -6.28f, 6.28f) |
			ImGui::DragFloat("体: 溜め", &chargeTargetAngle, 0.01f, -6.28f, 6.28f) |
			ImGui::DragFloat("体: 振り", &attackTargetAngle, 0.01f, -6.28f, 6.28f) |
			ImGui::DragFloat("体: 戻り", &recoveryTargetAngle, 0.01f, -6.28f, 6.28f) |
			ImGui::DragFloat("武器: 開始", &weaponStartAngle, 0.01f, -6.28f, 6.28f) |
			ImGui::DragFloat("武器: 溜め", &weaponChargeTargetAngle, 0.01f, -6.28f, 6.28f) |
			ImGui::DragFloat("武器: 振り", &weaponAttackTargetAngle, 0.01f, -6.28f, 6.28f) |
			ImGui::DragFloat("武器: 戻り", &weaponRecoveryTargetAngle, 0.01f, -6.28f, 6.28f);
		if (changed) {
			GetGlobalVariables()->SetValue(className, "startAngle", startAngle);
			GetGlobalVariables()->SetValue(className, "chargeTargetAngle", chargeTargetAngle);
			GetGlobalVariables()->SetValue(className, "attackTargetAngle", attackTargetAngle);
			GetGlobalVariables()->SetValue(className, "recoveryTargetAngle", recoveryTargetAngle);
			GetGlobalVariables()->SetValue(className, "weaponStartAngle", weaponStartAngle);
			GetGlobalVariables()->SetValue(className, "weaponChargeTargetAngle", weaponChargeTargetAngle);
			GetGlobalVariables()->SetValue(className, "weaponAttackTargetAngle", weaponAttackTargetAngle);
			GetGlobalVariables()->SetValue(className, "weaponRecoveryTargetAngle", weaponRecoveryTargetAngle);
		}
	}

	if (ImGui::CollapsingHeader("モデル配置（仮モデル用）")) {
		ImGuiUtility::EditTransform(localTransform_, rotatedEdit_, "Base", 0.1f);
		ImGuiUtility::EditTransform(bodyLocalTransform_, bodyRotatedEdit_, "Body", 0.001f);
		ImGuiUtility::EditTransform(headLocalTransform_, headRotatedEdit_, "Head", 0.001f);
		ImGuiUtility::EditTransform(arm_LLocalTransform_, arm_LRotatedEdit_, "Arm_L", 0.001f);
		ImGuiUtility::EditTransform(arm_RLocalTransform_, arm_RRotatedEdit_, "Arm_R", 0.001f);
	}

	ImGui::End();
#endif // USE_IMGUI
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
