#pragma once
#include "Engine/NemoEngine.h"
#include "../GameObject.h"
#include "Game/Collision/Collider.h"

class Bullet : public GameObject, public Collider {
public:
	virtual void Initialize(const Vector3& spawnPoint, const Vector3& velocity) = 0;
	virtual void Update() override = 0;
	virtual void Draw() override;

	bool IsDead() const { return isDead_; };
protected:
	Model model_;


	//消えるまでの時間
	float deathTimer_;
	bool isDead_ = false;
};
