#include "Enemy.h"

using namespace NemoEngine;

//====================================================
//初期化:更新:描画
//====================================================

void Enemy::Initialize(const std::map<std::string, Model*>& models) {
	models_[bodyName] = models.at(bodyName);
	bodyParent_.Initialize(&worldTransform_);

	models_[arm_LName] = models.at(arm_LName);
	arm_LParent_.Initialize(&worldTransform_);

	models_[arm_RName] = models.at(arm_RName);
	arm_RParent_.Initialize(&worldTransform_);

	localTransform_.translate.y = GetHalfSize().y;
}

void Enemy::Update() {
	float angle = kRotateSpeed * GetDeltaTime();

	Quaternion rotation = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), angle);
	localTransform_.rotation *= rotation;
	Vector3 move = QuaternionMath::RotateVector(localTransform_.rotation, { 0.0f,0.0f,kMoveSpeed * GetDeltaTime() });

	//腕を振る移動アニメーション
	armAngle += kArmAngleSpeed * GetDeltaTime();
	arm_LLocalTransform_.translate = Physics::AdvanceCircularMotion(arm_LBaseTranslate, kArmRotateOffset, Vector3(1.0f, 0.0f, 0.0f), armAngle);
	arm_RLocalTransform_.translate = Physics::AdvanceCircularMotion(arm_RBaseTranslate, kArmRotateOffset, Vector3(1.0f, 0.0f, 0.0f), armAngle);

	localTransform_.translate += move;
#ifdef USE_IMGUI
	ImGui::Begin("EnemySet");

	ImGui::DragFloat3("EnemyTranslate", &localTransform_.translate.x, 0.01f);
	ImGui::End();

#endif // USE_IMGUI


	localTransform_.translate.y = (std::max)(localTransform_.translate.y, GetHalfSize().y);
}

void Enemy::PostUpdate() {
	worldTransform_ = localTransform_;
	modelTransforms_[bodyName] = bodyParent_.EvaluateParentTransform() * bodyLocalTransform_;
	modelTransforms_[arm_LName] = arm_LParent_.EvaluateParentTransform() * arm_LLocalTransform_;
	modelTransforms_[arm_RName] = arm_RParent_.EvaluateParentTransform() * arm_RLocalTransform_;
}


//====================================================
//調整値の登録と適応関数
//====================================================


void Enemy::RegisterGlobalVariables() {
	GetGlobalVariables()->CreatGroup(className);
	GetGlobalVariables()->AddItem(className, "kSize", kSize);
	GetGlobalVariables()->AddItem(className, "kRotateSpeed", kRotateSpeed);
	GetGlobalVariables()->AddItem(className, " kMoveSpeed", kMoveSpeed);
	GetGlobalVariables()->AddItem(className, " kArmRotateOffset", kArmRotateOffset);

}

void Enemy::ApplyGlobalVariables() {
	kSize = GetGlobalVariables()->GetValue<Vector3>(className, "kSize");
	kRotateSpeed = GetGlobalVariables()->GetValue<float>(className, "kRotateSpeed");
	kMoveSpeed = GetGlobalVariables()->GetValue<float>(className, " kMoveSpeed");
	kArmRotateOffset = GetGlobalVariables()->GetValue<Vector3>(className, " kArmRotateOffset");
}
