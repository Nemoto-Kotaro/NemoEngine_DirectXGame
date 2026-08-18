#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "../Object/Player/Player.h"
#include "../Object/Boss/Boss.h"
#include "../Collision/CollisionManager.h"
#include "../System/FollowCamera/FollowCamera.h"
#include "../System/LookOn/LockOn.h"
#include "../System/LookOn/LockOnUI.h"
#include "../World/SkyDome.h"
#include "../World/Ground.h"
#include <memory>

// Enemyを抜いた戦闘用GameScene。Player、Camera、World、Bossをここで管理する。
class GameScene : public NemoEngine::BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void PostUpdate() override;
	void Draw() override;

	FollowCamera followCamera_;
	std::unique_ptr<LockOn> lockOn_;
	LockOnReticle reticle_;
	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<Ground> ground_;

	std::unique_ptr<Player> player_;
	std::unique_ptr<Boss> boss_;
	NemoEngine::Model playerBodyModel_;
	NemoEngine::Model playerHeadModel_;
	NemoEngine::Model playerArmLModel_;
	NemoEngine::Model playerArmRModel_;
	NemoEngine::Model playerWeaponModel_;

	CollisionManager collisionManager_;

	void RegisterGlobalVariables();
	void ApplyGlobalVariables();
	void ResolveCollisions();
};
