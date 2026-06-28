#include "Player.h"
#include <algorithm>
#include <numbers>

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

	InitializeFloatingGimmick();
}

void Player::Update() {
	Move();
	localTransform_.translate.y = (std::max)(localTransform_.translate.y, GetHalfSize().y);


	UpdateFloatingGimmick();
}

void Player::PostUpdate() {
	worldTransform_ = localTransform_;
	modelTransforms_[bodyName] = bodyParent_.EvaluateParentTransform() * bodyLocalTransform_;
	modelTransforms_[headName] = headParent_.EvaluateParentTransform() * headLocalTransform_;
	modelTransforms_[arm_LName] = arm_LParent_.EvaluateParentTransform() * arm_LLocalTransform_;
	modelTransforms_[arm_RName] = arm_RParent_.EvaluateParentTransform() * arm_RLocalTransform_;
}

void Player::OnCollision() {
	isDead_ = true;
}

//====================================================
//調整値の登録と適応関数
//====================================================


void Player::RegisterGlobalVariables() {
	NemoEngine::GetGlobalVariables()->CreatGroup(className);

	NemoEngine::GetGlobalVariables()->AddItem(className, "kCharacterSpeed", kCharacterSpeed);
}

void Player::ApplyGlobalVariables() {
	kCharacterSpeed = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kCharacterSpeed");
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

	Vector3 forward = QuaternionMath::RotateVector(cameraTransform_->rotation, Vector3(0.0f, 0.0f, 1.0f));

	forward.y = 0.0f;
	forward = Vector3Math::Normalize(forward);


	Vector3 right = QuaternionMath::RotateVector(cameraTransform_->rotation, Vector3(1.0f, 0.0f, 0.0f));

	right.y = 0.0f;
	right = Vector3Math::Normalize(right);
	Vector2 stick = NemoEngine::GetLeftStick();

	Vector3 move = forward * stick.y + right * stick.x;

	localTransform_.translate += move * kCharacterSpeed * NemoEngine::GetDeltaTime();

	if (Vector3Math::Length(move) > 0.0f) {
		Vector3 direction = move;
		direction.y = 0.0f;
		direction = Vector3Math::Normalize(direction);
		localTransform_.rotation = QuaternionMath::LookRotation(direction, Vector3(0.0f, 1.0f, 0.0f));
	}
}


void Player::UpdateFloatingGimmick() {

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

	ImGui::DragFloat("kFloatingCycle",&kFloatingCycle,0.001f,0.0001f);
	ImGui::DragFloat("kFloatingHeight",&kFloatingHeight,0.001f, 0.0001f);
	ImGui::DragFloat(" kArmAngle",&kArmAngle,0.001f, 0.0001f);

	ImGui::End();
#endif // USE_IMGUI

	floatingParameter_ += (2.0f * std::numbers::pi_v<float>) * NemoEngine::GetDeltaTime() / kFloatingCycle;
	floatingParameter_ = std::fmod(floatingParameter_, 2.0f * std::numbers::pi_v<float>);

	localTransform_.translate.y = std::sin(floatingParameter_) * kFloatingHeight + GetHalfSize().y;
	localTransform_.translate.y = std::sin(floatingParameter_) * kFloatingHeight + GetHalfSize().y;

	float angle = std::sin(floatingParameter_) * kArmAngle;
	arm_LLocalTransform_.rotation =QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f),angle);
	arm_RLocalTransform_.rotation =QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f),angle);
}