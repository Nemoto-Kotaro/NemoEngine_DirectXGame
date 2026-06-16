#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "Enemy.h"
#include "Player.h"
#include "Engine/AI/BehaviorTree/BehaviorTree.h"

class Scene1 : public BaseScene{
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;
	Sprite sprite_;
	Sprite spriteGround_;
private:
	std::unique_ptr<Enemy> enemy_;
	std::unique_ptr<Player> player_;
};

