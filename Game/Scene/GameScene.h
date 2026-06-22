#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "../Object/Player.h"
#include "../Object/Enemy/Enemy.h"
#include <memory>

class GameScene : public BaseScene{
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	
	std::unique_ptr<Player> player_;
	std::unique_ptr<Enemy> enemy_;

	void RegisterGlobalVariables();
	void ApplyGlobalVariables();
};

