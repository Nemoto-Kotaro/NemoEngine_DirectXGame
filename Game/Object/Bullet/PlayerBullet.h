#pragma once
#include "Engine/NemoEngine.h"
#include "Bullet.h"

class PlayerBullet :public Bullet {
public:
	void Initialize(const Vector3& spawnPoint, const Quaternion& direction, float speed)override;
	void Update() override;
	void OnCollision() override {};
private:

	Vector3 velocity_;

	static inline float kLifeTime = 3.0f;
	static inline float kColliderRadius = 0.5f;
};

