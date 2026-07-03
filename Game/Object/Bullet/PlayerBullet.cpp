#include "PlayerBullet.h"



void PlayerBullet::Initialize(const Vector3& spawnPoint, const Quaternion& direction, float speed) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_PlayerBullet);
	collider_.SetMask(~(CollisionLayer_Player | CollisionLayer_PlayerBullet));

	model_ = NemoEngine::ModelLoad("resources/Models/Bullet/PlayerBullet.obj");
	deathTimer_ = kLifeTime;
	worldTransform_.translate = spawnPoint;
	worldTransform_.rotation = direction;
	velocity_ = QuaternionMath::RotateVector(direction, Vector3(0.0f, 0.0f, 1.0f)) * speed;
	speed_ = speed;
}



void PlayerBullet::Update() {
	deathTimer_ -= NemoEngine::GetDeltaTime();
	if (deathTimer_ <= 0.0f) {
		isDead_ = true;
	}

	worldTransform_.translate += velocity_ * NemoEngine::GetDeltaTime();
}