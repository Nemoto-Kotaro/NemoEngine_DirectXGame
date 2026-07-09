#include "Player.h"
#include <algorithm>
#include "../../System/LookOn/LockOn.h"

//====================================================
//初期化:更新:描画
//====================================================

void Player::Initialize(const std::map<std::string, Model*>& models) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_Player);
	collider_.SetMask(~(CollisionLayer_Player));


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

	localTransform_.translate.y = (std::max)(localTransform_.translate.y, GetHalfSize().y);
}

void Player::PostUpdate() {
	worldTransform_ = localTransform_;
	modelTransforms_[bodyName] = bodyParent_.EvaluateParentTransform() * bodyLocalTransform_;
	modelTransforms_[headName] = headParent_.EvaluateParentTransform() * headLocalTransform_;
	modelTransforms_[arm_LName] = arm_LParent_.EvaluateParentTransform() * arm_LLocalTransform_;
	modelTransforms_[arm_RName] = arm_RParent_.EvaluateParentTransform() * arm_RLocalTransform_;
	modelTransforms_[weaponName] = weaponParent_.EvaluateParentTransform() * weaponLocalTransform_;
}

void Player::Draw() {
	for (const auto& model : models_) {
		const std::string& name = model.first;
		if (weaponName != name || (behavior_ == Behavior::kAttack)) {
			NemoEngine::DrawModel(*model.second, modelTransforms_[name]);
		}
	}
}

void Player::OnCollision() {
	isDead_ = true;
}

//====================================================
//調整値の登録と適応関数
//====================================================


void Player::RegisterGlobalVariables() {
	NemoEngine::GetGlobalVariables()->CreatGroup(className);

	NemoEngine::GetGlobalVariables()->AddItem(className, "kSize", kSize);
	NemoEngine::GetGlobalVariables()->AddItem(className, "kColliderRadius", kColliderRadius);
	NemoEngine::GetGlobalVariables()->AddItem(className, "kCharacterSpeed", kCharacterSpeed);
	NemoEngine::GetGlobalVariables()->AddItem(className, "kFloatingCycle", kFloatingCycle);
	NemoEngine::GetGlobalVariables()->AddItem(className, "kFloatingHeight", kFloatingHeight);
	NemoEngine::GetGlobalVariables()->AddItem(className, "kArmAngle", kArmAngle);
	NemoEngine::GetGlobalVariables()->AddItem(className, "kChargeTime", kChargeTime);
	NemoEngine::GetGlobalVariables()->AddItem(className, "kAttackTime", kAttackTime);
	NemoEngine::GetGlobalVariables()->AddItem(className, "kRecoveryTime", kRecoveryTime);
	NemoEngine::GetGlobalVariables()->AddItem(className, "startAngle", startAngle);
	NemoEngine::GetGlobalVariables()->AddItem(className, "chargeTargetAngle", chargeTargetAngle);
	NemoEngine::GetGlobalVariables()->AddItem(className, "attackTargetAngle", attackTargetAngle);
	NemoEngine::GetGlobalVariables()->AddItem(className, "recoveryTargetAngle", recoveryTargetAngle);
}

void Player::ApplyGlobalVariables() {
	kSize = NemoEngine::GetGlobalVariables()->GetValue<Vector3>(className, "kSize");
	kColliderRadius = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kColliderRadius");
	kCharacterSpeed = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kCharacterSpeed");
	kFloatingCycle = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kFloatingCycle");
	kFloatingHeight = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kFloatingHeight");
	kArmAngle = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kArmAngle");
	kChargeTime = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kChargeTime");
	kAttackTime = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kAttackTime");
	kRecoveryTime = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kRecoveryTime");
	startAngle = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "startAngle");
	chargeTargetAngle = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "chargeTargetAngle");
	attackTargetAngle = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "attackTargetAngle");
	recoveryTargetAngle = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "recoveryTargetAngle");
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

	if (NemoEngine::IsPadConnected()) {
		if (NemoEngine::IsPadTrigger(XINPUT_GAMEPAD_A)) {
			behaviorRequest_ = Behavior::kAttack;
		}
	}
}

//==============Attack(攻撃)==============
void  Player::BehaviorAttackInitialize() {
	attackPhaseTimer_ = 0.0f;
	attackPhase_ = AttacPhase::kCharge;

}

void Player::BehaviorAttackUpdate() {
	attackPhaseTimer_ += NemoEngine::GetDeltaTime();
	if (lockOn_ && lockOn_->ExistTarget()) {
		//ロックオン中ならそっちの方向を向く

		Vector3 lockOnTargetPos = lockOn_->GetTargetPosition();
		Vector3 dir = Vector3Math::Normalize(lockOnTargetPos - worldTransform_.translate);

		Quaternion yaw = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), std::atan2(dir.x, dir.z));
		LookRotate(yaw);
	}

	switch (attackPhase_) {
		case Player::AttacPhase::kCharge:
		{
			float t = attackPhaseTimer_ / kChargeTime;
			t = std::clamp(t, 0.0f, 1.0f);

			float currentAngle_ = std::lerp(startAngle, chargeTargetAngle, t);
			Quaternion rotation = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), currentAngle_ * std::numbers::pi_v<float>);
			Quaternion offset = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), std::numbers::pi_v<float> *1.0f);
			weaponLocalTransform_.rotation = rotation;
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
			Quaternion offset = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), std::numbers::pi_v<float> *1.0f);
			weaponLocalTransform_.rotation = rotation;
			arm_LLocalTransform_.rotation = rotation * offset;
			arm_RLocalTransform_.rotation = rotation * offset;


			Vector3 forward = QuaternionMath::RotateVector(localTransform_.rotation, Vector3(0.0f, 0.0f, 1.0f));

			float moveDistance = 10.0f * NemoEngine::GetDeltaTime();

			if (lockOn_ && lockOn_->ExistTarget()) {

				Vector3 toTarget = lockOn_->GetTargetPosition() - worldTransform_.translate;
				float distance = Vector3Math::Length(toTarget);
				float minDistance = 1.2f;
				float remain = (std::max)(distance - minDistance, 0.0f);
				moveDistance = (std::min)(moveDistance, remain);
			}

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
			Quaternion offset = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), std::numbers::pi_v<float> *1.0f);
			weaponLocalTransform_.rotation = rotation;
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
	if (!NemoEngine::IsPadConnected()) {
		return;
	}


	Vector3 move;
	Vector2 stick = NemoEngine::GetLeftStick();

	if (Vector3Math::Length(Vector3(stick.x, 0.0f, stick.y)) > kMovingDeadZone) {
		Vector3 forward = QuaternionMath::RotateVector(cameraTransform_->rotation, Vector3(0.0f, 0.0f, 1.0f));
		forward.y = 0.0f;
		forward = Vector3Math::Normalize(forward);

		Vector3 right = QuaternionMath::RotateVector(cameraTransform_->rotation, Vector3(1.0f, 0.0f, 0.0f));

		right.y = 0.0f;
		right = Vector3Math::Normalize(right);

		move = forward * stick.y + right * stick.x;

		localTransform_.translate += move * kCharacterSpeed * NemoEngine::GetDeltaTime();
	}


	if (Vector3Math::Length(move) > 0.0f) {
		Vector3 direction = move;
		direction.y = 0.0f;
		direction = Vector3Math::Normalize(direction);
		Quaternion targetRotation = QuaternionMath::LookRotation(direction, Vector3(0.0f, 1.0f, 0.0f));
		const float rotateSpeed = kRotateSpeed * std::numbers::pi_v<float>;
		LookRotate(targetRotation);
	} else if (lockOn_ && lockOn_->ExistTarget()) {
		//ロックオン中ならそっちの方向を向く
		Vector3 lockOnTargetPos = lockOn_->GetTargetPosition();
		Vector3 dir = Vector3Math::Normalize(lockOnTargetPos - worldTransform_.translate);

		Quaternion yaw = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), std::atan2(dir.x, dir.z));
		LookRotate(yaw);
	}
}


void Player::UpdateFloatingGimmick() {


	floatingParameter_ += (2.0f * std::numbers::pi_v<float>) * NemoEngine::GetDeltaTime() / kFloatingCycle;
	floatingParameter_ = std::fmod(floatingParameter_, 2.0f * std::numbers::pi_v<float>);

	localTransform_.translate.y = std::sin(floatingParameter_) * kFloatingHeight + GetHalfSize().y;
	localTransform_.translate.y = std::sin(floatingParameter_) * kFloatingHeight + GetHalfSize().y;

	float angle = std::sin(floatingParameter_) * kArmAngle;
	arm_LLocalTransform_.rotation = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), angle);
	arm_RLocalTransform_.rotation = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), angle);
}



//====================================================
//汎用処理など差し込み関数
//====================================================

void Player::ImGuiSetting() {
#ifdef USE_IMGUI

	ImGui::Begin("PlayerSetting");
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

	ImGui::End();
#endif // USE_IMGUI
	

}


void Player::LookRotate(const Quaternion& targetRotation) {
	const float rotateSpeed = kRotateSpeed * std::numbers::pi_v<float>;
	localTransform_.rotation = QuaternionMath::RotateTowards(localTransform_.rotation, targetRotation, rotateSpeed * NemoEngine::GetDeltaTime());
}