#include "PlayerBullet.h"



void PlayerBullet::Initialize(const Vector3& spawnPoint, const Vector3& velocity) {
	model_ = NemoEngine::ModelLoad("resources/Models/Bullet/Bullet.obj");

	transform_.translate = spawnPoint;
	transform_.rotation = QuaternionMath::LookRotation(Vector3Math::Normalize(velocity), { 0,1,0 });
	velocity_ = velocity;
}



void PlayerBullet::Update() {
	deathTimer_ -= NemoEngine::GetDeltaTime();
	if (deathTimer_ <= 0.0f) {
		isDead_ = true;
	}

	transform_.translate += velocity_ * NemoEngine::GetDeltaTime();
}



void PlayerBullet::Draw() {
	NemoEngine::DrawModel(model_, transform_);
}