#include "Enemy.h"

void Enemy::Initialize() {
	model_ = NemoEngine::ModelLoad("resources/Models/Enemy/ALEnemy.obj");
}


void Enemy::Update() {
	switch (phase_) {
		case Enemy::Phase::Approach:
		default:
		ApproachUpdate();

		break;
		case Enemy::Phase::Leave:
		LeaveUpdate();
		break;
	}

}


void Enemy::Draw() {
	NemoEngine::DrawModel(model_, transform_);
}

//====================================================
//調整値の登録と適応関数
//====================================================


void Enemy::RegisterGlobalVariables() {
	NemoEngine::GetGlobalVariables()->CreatGroup(className);

}

void Enemy::ApplyGlobalVariables() {
}


//====================================================
//更新処理関数
//====================================================


void Enemy::ApproachUpdate() {
	transform_.translate += approachVelocity_ * NemoEngine::GetDeltaTime();

	if (transform_.translate.z < 0.0f) {
		phase_ = Phase::Leave;
	}
}

void Enemy::LeaveUpdate() {
	transform_.translate += leaveVelocity_ * NemoEngine::GetDeltaTime();

}