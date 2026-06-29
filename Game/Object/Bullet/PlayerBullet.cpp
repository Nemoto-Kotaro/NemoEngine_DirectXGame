#include "PlayerBullet.h"



void PlayerBullet::Initialize(const Vector3& spawnPoint, const Vector3& velocity) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_PlayerBullet);
	collider_.SetMask(~(CollisionLayer_Player | CollisionLayer_PlayerBullet));

	model_ = NemoEngine::ModelLoad("resources/Models/Bullet/PlayerBullet.obj");
	deathTimer_ = kLifeTime;
	worldTransform_.translate = spawnPoint;
	Vector3 dir = Vector3Math::Normalize(velocity);

	float rotateY = std::atan2(dir.x, dir.z);
	float rotateX = std::atan2(-dir.y, std::sqrt(dir.x * dir.x + dir.z * dir.z));
	float roll = 0.0f;

	Quaternion qYaw = QuaternionMath::AxisAngle({ 0,1,0 }, rotateY);
	Quaternion qPitch = QuaternionMath::AxisAngle({ 1,0,0 }, rotateX);

	worldTransform_.rotation = qYaw * qPitch;
	velocity_ = velocity;
}



void PlayerBullet::Update() {
	deathTimer_ -= NemoEngine::GetDeltaTime();
	if (deathTimer_ <= 0.0f) {
		isDead_ = true;
	}

	worldTransform_.translate += velocity_ * NemoEngine::GetDeltaTime();
}