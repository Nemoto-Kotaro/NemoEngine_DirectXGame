#pragma once
#include "Engine/Math/Math.h"

//一応処理をまとめられるクラス。
class GameObject {
public:
	virtual ~GameObject() = default;
	virtual void Update() = 0;
	virtual void Draw() {};
	virtual void OnCollision() {}

	const Transform& GetTransform() const { return transform_; };
protected:
	Transform transform_;
	bool isActive_ = true;
	bool isDead_ = false;
};

