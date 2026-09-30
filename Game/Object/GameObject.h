#pragma once
#include <NemoEngine/Math/Math.h>

//一応処理をまとめられるクラス。
class GameObject {
public:
	virtual ~GameObject() = default;
	virtual void Update() = 0;
	virtual void PostUpdate() {};
	virtual void Draw() {};
	virtual void OnCollision(const NemoEngine::CollisionInfo& collisionInfo) {}

	const NemoEngine::Transform& GetWorldTransform() const { return worldTransform_; };
protected:
	NemoEngine::Transform worldTransform_;
	bool isActive_ = true;
	bool isDead_ = false;
};

