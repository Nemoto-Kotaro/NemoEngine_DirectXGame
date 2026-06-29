#include "PlayerBullet.h"



void PlayerBullet::Initialize(const Vector3& spawnPoint, const Vector3& velocity) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_PlayerBullet);
	collider_.SetMask(~(CollisionLayer_Player | CollisionLayer_PlayerBullet));

	model_ = NemoEngine::ModelLoad("resources/Models/Bullet/PlayerBullet.obj");
	deathTimer_ = kLifeTime;
	worldTransform_.translate = spawnPoint;
	worldTransform_.rotation = QuaternionMath::LookRotation(Vector3Math::Normalize(velocity), { 0,1,0 });
	velocity_ = velocity;
}



void PlayerBullet::Update() {
	deathTimer_ -= NemoEngine::GetDeltaTime();
	if (deathTimer_ <= 0.0f) {
		isDead_ = true;
	}

	worldTransform_.translate += velocity_ * NemoEngine::GetDeltaTime();
}