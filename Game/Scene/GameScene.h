#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "../Object/Player/Player.h"
#include "../Object/Player/PlayerContext.h"
#include "../Object/Enemy/Enemy.h"
#include "../System/BulletManager.h"
#include "../Collision/CollisionManager.h"
#include <memory>
#include <list>

class GameScene : public BaseScene{
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	
	std::unique_ptr<Player> player_;
	std::unique_ptr<Enemy> enemy_;
	BulletManager bulletManger_;
	CollisionManager collisionManager_;

	void RegisterGlobalVariables();
	void ApplyGlobalVariables();

	void ResolveCollisions();

	PlayerContextData CreatePlayerContext() const;
};

