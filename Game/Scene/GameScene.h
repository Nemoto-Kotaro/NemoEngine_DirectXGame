#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "../Object/Player/Player.h"
#include "../Object/Player/PlayerContext.h"
#include "../Collision/CollisionManager.h"
#include "../System/FollowCamera/FollowCamera.h"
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

	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<Ground> ground_;

	std::unique_ptr<Player> player_;

	CollisionManager collisionManager_;

	void RegisterGlobalVariables();
	void ApplyGlobalVariables();

	void ResolveCollisions();

	PlayerContextData CreatePlayerContext() const;
};

