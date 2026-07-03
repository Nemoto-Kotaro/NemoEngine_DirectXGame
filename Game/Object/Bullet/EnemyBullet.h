#pragma once
#include "Engine/NemoEngine.h"
#include "Bullet.h"
#include "../Player/PlayerContext.h"

class EnemyBullet :public Bullet {
public:
	void Initialize(const Vector3& spawnPoint, const Quaternion& direction, float speed)override;
	void Update() override;
	void OnCollision() override {};

private:

	PlayerContextData playerData_;

	static inline float kLifeTime = 3.0f;
	static inline float kColliderRadius = 0.5f;
	static inline float kHomingSpeed = 1.0f;
public:
	void SetPlayerData(const PlayerContextData& playerData) { playerData_ = playerData; };
};
