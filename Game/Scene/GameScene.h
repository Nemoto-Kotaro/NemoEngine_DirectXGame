#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "../Object/Player/Player.h"
#include "../Object/Player/PlayerContext.h"
#include "../Object/Enemy/Enemy.h"
#include "../System/BulletManager.h"
#include "../Collision/CollisionManager.h"
#include "../System/RailCamera.h"
#include "../System/LockOn.h"
#include "../World/SkyDome.h"
#include "../World/Ground.h"
#include <memory>
#include <list>
#include <sstream>

class GameScene : public BaseScene{
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	void PostUpdate() override;

	RailCamera railCamera_;
	
	SkyDome skyDome_;
	Ground ground_;

	std::unique_ptr<Player> player_;
	std::list<std::unique_ptr<Enemy>> enemies_;
	BulletManager bulletManger_;
	CollisionManager collisionManager_;
	LockOn lockOn_;

	void RegisterGlobalVariables();
	void ApplyGlobalVariables();

	void ResolveCollisions();

	PlayerContextData CreatePlayerContext() const;


	std::stringstream enemyPopCommands;

	void LoadEnemyPopData();
	void UpdateEnemyPopCommands();

	bool isWait_ = false;
	float waitCount = 0.0f;
};

