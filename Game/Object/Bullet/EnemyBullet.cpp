#include "EnemyBullet.h"


void EnemyBullet::Initialize(const Vector3& spawnPoint, const Quaternion& direction, float speed) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_EnemyBullet);
	collider_.SetMask(~(CollisionLayer_Enemy | CollisionLayer_EnemyBullet));

	model_ = NemoEngine::ModelLoad("resources/Models/Bullet/EnemyBullet.obj");
	deathTimer_ = kLifeTime;
	worldTransform_.translate = spawnPoint;
	worldTransform_.rotation = direction;
	speed_ = speed;
}



void EnemyBullet::Update() {
	deathTimer_ -= NemoEngine::GetDeltaTime();
	if (deathTimer_ <= 0.0f) {
		isDead_ = true;
	}

	Vector3 targetDirection = Vector3Math::Normalize(playerData_.transform.translate - worldTransform_.translate);
	Quaternion targetRotation = QuaternionMath::LookRotation(targetDirection,Vector3(0.0f, 1.0f, 0.0f));
	Quaternion rotation = QuaternionMath::Slerp(worldTransform_.rotation, targetRotation, kHomingSpeed * NemoEngine::GetDeltaTime());
	Vector3 forward = QuaternionMath::RotateVector(rotation, Vector3(0.0f, 0.0f, 1.0f));
	worldTransform_.rotation = rotation;
	worldTransform_.translate += forward * speed_ * NemoEngine::GetDeltaTime();
}