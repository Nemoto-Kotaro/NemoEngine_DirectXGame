#include "Enemy.h"

void Enemy::Initialize() {
	model_ = NemoEngine::ModelLoad("resources/Models/Enemy/ALEnemy.obj");
}


void Enemy::Update() {
	transform_.translate += velocity_ * NemoEngine::GetDeltaTime();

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