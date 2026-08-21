#include "Player.h"
#include "Game/Object/Boss/Boss.h"
#include <algorithm>

using namespace NemoEngine;

//====================================================
//初期化:更新:描画
//====================================================

void Player::Initialize(const std::map<std::string, Model*>& models) {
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
}

void Player::Update() {
	ImGuiSetting();

	if (behaviorRequest_) {
		behavior_ = behaviorRequest_.value();

		switch (behavior_) {
			case Player::Behavior::kRoot:
			BehaviorRootInitialize();
			break;
			case Player::Behavior::kAttack:
			BehaviorAttackInitialize();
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
		default:
		break;
	}

	UpdateVerticalMovement();
	UpdateAttackCollider();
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
			boss->HitByAttack(collisionInfo.other, attackDirection);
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
	ImGui::Text("Move: WASD / Attack: Space");
	if (ImGui::DragFloat("Jump Speed", &kJumpSpeed, 0.1f, 0.0f, 30.0f)) {
		GetGlobalVariables()->SetValue(className, "kJumpSpeed", kJumpSpeed);
	}
	ImGui::Text("base");
	ImGuiUtility::EditTransform(localTransform_, rotatedEdit_, "Base", 0.1f);

	ImGui::Text("Body");
	ImGuiUtility::EditTransform(bodyLocalTransform_, bodyRotatedEdit_, "Body", 0.001f);
	ImGui::Text("Head");
	ImGuiUtility::EditTransform(headLocalTransform_, headRotatedEdit_, "Head", 0.001f);
	ImGui::Text("Arm_L");
	ImGuiUtility::EditTransform(arm_LLocalTransform_, arm_LRotatedEdit_, "Arm_L", 0.001f);
	ImGui::Text("Arm_R");
	ImGuiUtility::EditTransform(arm_RLocalTransform_, arm_RRotatedEdit_, "Arm_R", 0.001f);

	ImGui::SeparatorText("Weapon Swing");
	ImGui::DragFloat("Weapon Start", &weaponStartAngle, 0.01f);
	ImGui::DragFloat("Weapon Charge", &weaponChargeTargetAngle, 0.01f);
	ImGui::DragFloat("Weapon Attack", &weaponAttackTargetAngle, 0.01f);
	ImGui::DragFloat("Weapon Recovery", &weaponRecoveryTargetAngle, 0.01f);

	ImGui::End();
#endif // USE_IMGUI
	

}

void Player::LookRotate(const Quaternion& targetRotation) {
	const float rotateSpeed = kRotateSpeed * std::numbers::pi_v<float>;
	localTransform_.rotation = QuaternionMath::RotateTowards(localTransform_.rotation, targetRotation, rotateSpeed * GetDeltaTime());
}
