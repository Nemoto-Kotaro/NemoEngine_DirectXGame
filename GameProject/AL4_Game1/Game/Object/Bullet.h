#pragma once
#include <NemoEngine/NemoEngine.h>
#include <NemoEngine/World/Object3D/Object3D.h>


class Bullet : public NemoEngine::Object3D {
public:
	virtual void Initialize(const NemoEngine::Vector3& spawnPoint, const NemoEngine::Vector3& velocity) = 0;
	virtual void OnUpdate() override = 0;
	virtual void OnDraw() override;

	bool IsDead() const { return isDead_; };

protected:
	//消えるまでの時間
	float deathTimer_;
	bool isDead_ = false;
};
