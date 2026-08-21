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
#include <vector>

// Enemyを抜いた戦闘用GameScene。Player、Camera、World、Bossをここで管理する。
class GameScene : public NemoEngine::BaseScene {
private:
	//=============シーン処理=============

	void Initialize() override;
	void Update() override;
	void PostUpdate() override;
	void Draw() override;

	//=============カメラとワールド=============

	FollowCamera followCamera_;
	std::unique_ptr<LockOn> lockOn_;
	LockOnReticle reticle_;
	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<Ground> ground_;

	//=============ゲームオブジェクト=============

	std::unique_ptr<Player> player_;
	std::unique_ptr<Boss> boss_;
	NemoEngine::Model playerBodyModel_;
	NemoEngine::Model playerHeadModel_;
	NemoEngine::Model playerArmLModel_;
	NemoEngine::Model playerArmRModel_;
	NemoEngine::Model playerWeaponModel_;
	NemoEngine::Model bossKomaModel_;
	NemoEngine::Model bossKomaHeadModel_;

	//=============衝突判定=============

	CollisionManager collisionManager_;

	//=============フィールド境界=============

	NemoEngine::Vector3 arenaCenter_ = { 0.0f, 0.0f, 0.0f };
	float arenaRadius_ = 27.4f;

	//=============演出調整=============
	float komaSpawnShakeDuration_ = 0.15f;
	NemoEngine::Vector3 komaSpawnShakeAmplitude_ = { 0.12f, 0.12f, 0.02f };

	//=============シーン内処理=============

	void RegisterGlobalVariables();
	void ApplyGlobalVariables();
	void ResolveCollisions();
	void KeepPlayerInsideArena();
	void DrawArenaBoundary() const;
};
