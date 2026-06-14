#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "Enemy.h"
#include "Engine/AI/BehaviorTree/BehaviorTree.h"

class Scene1 : public BaseScene{
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	std::unique_ptr<Enemy> enemy_;
};

