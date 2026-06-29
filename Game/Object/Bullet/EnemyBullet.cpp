#include "EnemyBullet.h"


void EnemyBullet::Initialize(const Vector3& spawnPoint, const Vector3& velocity) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_EnemyBullet);
	collider_.SetMask(~(CollisionLayer_Enemy | CollisionLayer_EnemyBullet));

	model_ = NemoEngine::ModelLoad("resources/Models/Bullet/EnemyBullet.obj");
	deathTimer_ = kLifeTime;
	worldTransform_.translate = spawnPoint;
	worldTransform_.rotation = QuaternionMath::LookRotation(Vector3Math::Normalize(velocity), { 0,1,0 });
	velocity_ = velocity;
}



void EnemyBullet::Update() {
	deathTimer_ -= NemoEngine::GetDeltaTime();
	if (deathTimer_ <= 0.0f) {
		isDead_ = true;
	}

	worldTransform_.translate += velocity_ * NemoEngine::GetDeltaTime();
}