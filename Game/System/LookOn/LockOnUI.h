#pragma once
#include "Engine/Math/Math.h"
#include "Engine/NemoEngine.h"
class LockOn;

class LockOnReticle {
public:
	void Initialize();
	void Draw(const LockOn& lockOn, const Camera& camera);
private:
	Sprite sprite_;
	Vector2 size_ = { 8.0f,8.0f };
};

