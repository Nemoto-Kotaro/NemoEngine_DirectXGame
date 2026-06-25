#include "Player.h"
#include <algorithm>
#include "../../System/BulletManager.h"
#include "../Bullet/PlayerBullet.h"

//====================================================
//初期化:更新:描画
//====================================================

void Player::Initialize(BulletManager* bulletManger) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_Player);
	collider_.SetMask(~(CollisionLayer_Player | CollisionLayer_PlayerBullet));

	bulletManger_ = bulletManger;
	model_ = NemoEngine::ModelLoad("resources/Models/ALPlayer/AL3Player.obj");
}


void Player::Update() {

	ImGui::Begin("Player");
	ImGui::DragFloat3("taraslete", &transform_.translate.x, 0.1f);
	ImGui::End();

	Rotate();
	Move();
	Attack();

	


	transform_.translate.x = std::clamp(transform_.translate.x, -kMoveLimitX + GetHalfSize().x, kMoveLimitX - GetHalfSize().x);
	transform_.translate.y = std::clamp(transform_.translate.y, -kMoveLimitY + GetHalfSize().y, kMoveLimitY - GetHalfSize().y);


}


void Player::Draw() {
	NemoEngine::DrawModel(model_, transform_);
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
	Vector3 move = { 0.0f,0.0f,0.0f };

	if (NemoEngine::IsKeyPress(DIK_A)) {
		move.x -= kCharacterSpeed;
	} else if (NemoEngine::IsKeyPress(DIK_D)) {
		move.x += kCharacterSpeed;
	}

	if (NemoEngine::IsKeyPress(DIK_W)) {
		move.y += kCharacterSpeed;
	} else if (NemoEngine::IsKeyPress(DIK_S)) {
		move.y -= kCharacterSpeed;
	}

	transform_.translate += move * NemoEngine::GetDeltaTime();
}

void Player::Rotate() {
	if (NemoEngine::IsKeyPress(DIK_LEFT)) {
		Quaternion rotate = QuaternionMath::RotateY(-kRotSpeed * NemoEngine::GetDeltaTime());
		transform_.rotation = QuaternionMath::Multiply(transform_.rotation, rotate);
	} else if (NemoEngine::IsKeyPress(DIK_RIGHT)) {
		Quaternion rotate = QuaternionMath::RotateY(kRotSpeed * NemoEngine::GetDeltaTime());
		transform_.rotation = QuaternionMath::Multiply(transform_.rotation, rotate);
	}
}

void Player::Attack() {
	if (NemoEngine::IsKeyTrigger(DIK_SPACE)) {
		std::unique_ptr<PlayerBullet> bullet = std::make_unique<PlayerBullet>();
		Vector3 velocity = QuaternionMath::RotateVector(transform_.rotation, bulletVelocity_);

		bullet->Initialize(transform_.translate, velocity);
		bulletManger_->AddPlayerBullet(std::move(bullet));
	}
}
