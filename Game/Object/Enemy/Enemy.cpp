#include "Enemy.h"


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
	float angle = kRotateSpeed * NemoEngine::GetDeltaTime();

	Quaternion rotation = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), angle);
	localTransform_.rotation *= rotation;
	Vector3 move = QuaternionMath::RotateVector(localTransform_.rotation, { 0.0f,0.0f,kMoveSpeed * NemoEngine::GetDeltaTime() });

	//腕を振る移動アニメーション
	armAngle += kArmAngleSpeed * NemoEngine::GetDeltaTime();
	arm_LLocalTransform_.translate = Physics::AdvanceCircularMotion(arm_LBaseTranslate, kArmRotateOffset, Vector3(1.0f, 0.0f, 0.0f), armAngle);
	arm_RLocalTransform_.translate = Physics::AdvanceCircularMotion(arm_RBaseTranslate, kArmRotateOffset, Vector3(1.0f, 0.0f, 0.0f), armAngle);

	localTransform_.translate += move;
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
	NemoEngine::GetGlobalVariables()->CreatGroup(className);
	NemoEngine::GetGlobalVariables()->AddItem(className, "kSize", kSize);
	NemoEngine::GetGlobalVariables()->AddItem(className, "kRotateSpeed", kRotateSpeed);
	NemoEngine::GetGlobalVariables()->AddItem(className, " kMoveSpeed", kMoveSpeed);
	NemoEngine::GetGlobalVariables()->AddItem(className, " kArmRotateOffset", kArmRotateOffset);

}

void Enemy::ApplyGlobalVariables() {
	kSize = NemoEngine::GetGlobalVariables()->GetValue<Vector3>(className, "kSize");
	kRotateSpeed = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kRotateSpeed");
	kMoveSpeed = NemoEngine::GetGlobalVariables()->GetValue<float>(className, " kMoveSpeed");
	kArmRotateOffset = NemoEngine::GetGlobalVariables()->GetValue<Vector3>(className, " kArmRotateOffset");
}
