#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "../Object/Player/Player.h"
#include "../Object/Boss/Boss.h"
#include "../Collision/CollisionManager.h"
#include "../System/FollowCamera/FollowCamera.h"
#include "../System/LookOn/LockOn.h"
#include "../System/LookOn/LockOnUI.h"
#include "../System/Particle/Particle.h"
#include "../Object/ShockWave/ShockWave.h"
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
	std::vector<std::unique_ptr<ShockWave>> shockWaves_;
	NemoEngine::Model playerModel_;
	NemoEngine::Model playerHandModel_;
	NemoEngine::Model playerWeaponModel_;
	NemoEngine::Model bossKomaModel_;
	NemoEngine::Model bossKomaHeadModel_;
	NemoEngine::Model bossLeftHandModel_;
	NemoEngine::Model bossRightHandModel_;
	NemoEngine::Model shockWaveModel_;

	//=============衝突判定=============

	CollisionManager collisionManager_;

	//=============フィールド境界=============

	NemoEngine::Vector3 arenaCenter_ = { 0.0f, 0.0f, 0.0f };
	float arenaRadius_ = 27.4f;

	//=============演出調整=============
	float komaSpawnShakeDuration_ = 0.15f;
	NemoEngine::Vector3 komaSpawnShakeAmplitude_ = { 0.12f, 0.12f, 0.02f };

	//=============コマ命中エフェクト=============

	Particle komaHitEffect_;
	Particle defeatStarEffect_;
	NemoEngine::Sprite battleStartFlashSprite_;
	NemoEngine::Sprite battleStartCutInSprite_;
	float battleStartCutInTimer_ = 0.0f;
	float battleStartCutInExitTimer_ = 0.0f;
	bool isBattleStartCutInExiting_ = false;
	static inline float kBattleStartFlashDuration = 0.36f;
	static inline float kBattleStartFlashMaxAlpha = 0.65f;
	static inline int32_t kBattleStartFlashCount = 3;
	static inline float kBattleStartCutInExitTime = 0.25f;
	static constexpr float kBattleStartInputWaitTime = 0.15f;

	//=============ヒットストップ=============

	float hitStopTimer_ = 0.0f;
	bool isBossIntroCameraActive_ = false;
	static inline float kHitStopDuration = 0.06f;

	//=============ゲームオーバー=============

	bool isGameOver_ = false;
	float gameOverFadeTime_ = 0.0f;
	float deathGameOverWaitTime_ = 0.0f;
	NemoEngine::Sprite gameOverOverlaySprite_;
	static constexpr const char* className = "GameScene";
	static inline float kGameOverFadeDuration = 0.45f;
	static inline float kGameOverMaxAlpha = 0.85f;
	static inline float kDeathGameOverDelay = 0.45f;

	//=============シーン内処理=============

	void RegisterGlobalVariables();
	void ApplyGlobalVariables();
	void ResolveCollisions();
	void KeepPlayerInsideArena();
	void DrawArenaBoundary() const;
	void InitializeKomaHitEffect();
	void EmitKomaHitEffect(const NemoEngine::Vector3& position, const NemoEngine::Vector3& direction);
	void InitializeDefeatStarEffect();
	void EmitDefeatStarEffect(const NemoEngine::Vector3& position);
	void DrawBattleStartFlash();
	void DrawBattleStartCutIn();
	void StartHitStop();
	void StartGameOver();
	void UpdateGameOver();
	void UpdateGameOverBackground();
	void DrawGameOver();
};
