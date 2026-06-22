#pragma once
#include "Engine/NemoEngine.h"

class PlayerBullet {
public:
	void Initialize(const Vector3& spawnPoint, const Vector3& velocity);
	void Update();
	void Draw();

	bool IsDead() const { return isDead_; };
private:
	Model model_;
	Texture texture_;

	Transform transform_;

	Vector3 velocity_;

	static inline float kLifeTime = 3.0f;
	float deathTimer_ = kLifeTime;
	bool isDead_ = false;
};

