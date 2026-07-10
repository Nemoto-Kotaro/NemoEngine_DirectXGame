#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "../Object/Player/Player.h"
#include "../Object/Enemy/Enemy.h"
#include "../Object/Player/PlayerContext.h"
#include "../Collision/CollisionManager.h"
#include "../System/FollowCamera/FollowCamera.h"
#include "../System/LookOn/LockOn.h"
#include "../System/LookOn/LockOnUI.h"
#include "../World/SkyDome.h"
#include "../World/Ground.h"
#include <memory>
#include <list>
#include <sstream>

class GameScene : public BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	void PostUpdate() override;
	FollowCamera followCamera_;
	std::unique_ptr<LockOn> lockOn_;
	LockOnReticle reticle_;

	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<Ground> ground_;

	std::unique_ptr<Player> player_;
	Model playerBodyModel_;
	Model playerHeadModel_;
	Model playerArm_LModel_;
	Model playerArm_RModel_;
	Model playerWeapon_;

	std::list< std::unique_ptr<Enemy>> enemies_;
	std::map<std::string, Model*> enemyModels_;
	Model enemyBodyModel_;
	Model enemyArm_LModel_;
	Model enemyArm_RModel_;

	CollisionManager collisionManager_;

	void RegisterGlobalVariables();
	void ApplyGlobalVariables();

	void ResolveCollisions();

	PlayerContextData CreatePlayerContext() const;


	std::stringstream enemyPopCommands;
	void LoadEnemies();
	void UpdateEnemyPopCommands();
};

