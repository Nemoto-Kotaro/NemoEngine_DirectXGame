#pragma once
#include "Engine/NemoEngine.h"
#include "Bullet.h"

class PlayerBullet :public Bullet {
public:
	void Initialize(const Vector3& spawnPoint, const Vector3& velocity)override;
	void Update() override;

private:

	Vector3 velocity_;

	static inline float kLifeTime = 3.0f;
};

