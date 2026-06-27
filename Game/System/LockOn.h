#pragma once
#include "Engine/NemoEngine.h"
#include "../Object/Enemy/Enemy.h"
#include "../Object/Player/Player.h"
#include <list>
#include <memory>
#include <utility>

class LockOn {
public:
	void Initialize();
	void Update(Player* player, std::list<std::unique_ptr<Enemy>>& enemies, const Camera& camera);
	void Draw();

	Enemy* GetTarget_() const { return target_; };
private:
	Sprite lockOnSprite_;
	Transform2D targetTransform_ = { {100.0f,100.0f},0.0f,{0.0f,0.0f} };

	Enemy* target_ = nullptr;

	static inline float kDistanceLockOn = 50.0f;
};

