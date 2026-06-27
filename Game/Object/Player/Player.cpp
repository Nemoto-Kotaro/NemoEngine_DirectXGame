#include "Player.h"
#include <algorithm>

//====================================================
//初期化:更新:描画
//====================================================

void Player::Initialize() {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_Player);
	collider_.SetMask(~(CollisionLayer_Player | CollisionLayer_PlayerBullet));

	localTransform_.translate.z = 8.0f;

	model_ = NemoEngine::ModelLoad("resources/Models/ALPlayer/AL3Player.obj");
}


void Player::Update() {

	Move();




	localTransform_.translate.y = (std::max)(localTransform_.translate.y,GetHalfSize().y);
}

void Player::PostUpdate() {
	worldTransform_ = parent_.EvaluateParentTransform() * localTransform_;
}


void Player::Draw() {
	NemoEngine::DrawModel(model_, worldTransform_);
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

void Player::Move() {



}
