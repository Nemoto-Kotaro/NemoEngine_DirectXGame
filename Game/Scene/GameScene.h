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
#include <array>
#include <memory>
#include <optional>
#include <vector>

// Enemyを抜いた戦闘用GameScene。Player、Camera、World、Bossをここで管理する。
class GameScene : public NemoEngine::BaseScene {
public:
	~GameScene() override;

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
	std::unique_ptr<SkyDome> clearSkyDome_;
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
	static inline float kFinalChasePlayerSpeedMultiplier = 2.2f;
	float skyClearFadeTimer_ = 0.0f;
	bool isSkyClearFadeActive_ = false;
	bool isDefeatTransitionPending_ = false;
	static inline float kSkyClearFadeDelay = 0.12f;
	static inline float kSkyClearFadeDuration = 1.20f;
	const NemoEngine::Sound* bgm_ = nullptr;
	std::optional<NemoEngine::SoundInstance> bgmInstance_;
	static inline float kBgmVolume = 0.55f;
	const NemoEngine::Sound* enterSe_ = nullptr;
	const NemoEngine::Sound* backTitleSe_ = nullptr;
	const NemoEngine::Sound* cutInSe_ = nullptr;
	const NemoEngine::Sound* starSe_ = nullptr;
	const NemoEngine::Sound* gameOverSe_ = nullptr;
	static inline float kEnterSeVolume = 0.85f;
	static inline float kBackTitleSeVolume = 0.85f;
	static inline float kCutInSeVolume = 0.85f;
	static inline float kStarSeVolume = 0.85f;
	static inline float kGameOverSeVolume = 0.85f;

	//=============コマ命中エフェクト=============

	Particle komaHitEffect_;
	Particle defeatStarEffect_;
	NemoEngine::Sprite battleStartFlashSprite_;
	NemoEngine::Sprite battleStartCutInSprite_;
	float battleStartCutInTimer_ = 0.0f;
	float battleStartCutInExitTimer_ = 0.0f;
	bool isBattleStartCutInExiting_ = false;
	bool isBattleStartCutInSePlayed_ = false;
	static inline float kBattleStartFlashDuration = 0.36f;
	static inline float kBattleStartFlashMaxAlpha = 0.65f;
	static inline int32_t kBattleStartFlashCount = 3;
	static inline float kBattleStartCutInExitTime = 0.25f;
	static constexpr float kBattleStartInputWaitTime = 0.15f;

	//=============戦闘HUD=============

	NemoEngine::Sprite bossNameSprite_;
	NemoEngine::Sprite bossHpBarSprite_;
	std::array<NemoEngine::Sprite, 4> bossHpSprites_;
	std::array<NemoEngine::Sprite, 5> playerHpSprites_;
	NemoEngine::Sprite keyboardOperationSprite_;
	NemoEngine::Sprite padOperationSprite_;
	int32_t displayedBossHealth_ = 4;
	int32_t blinkingBossHpIndex_ = -1;
	int32_t displayedPlayerHpCount_ = 5;
	int32_t blinkingPlayerHpIndex_ = -1;
	float bossHudIntroTimer_ = 0.0f;
	float bossHpBlinkTimer_ = 0.0f;
	float playerHudIntroTimer_ = 0.0f;
	float playerHpBlinkTimer_ = 0.0f;
	float operationIdleTimer_ = 0.0f;
	float operationUiAlpha_ = 1.0f;
	bool isBossHudVisible_ = false;
	static inline float kBossHudAppearTime = 0.55f;
	static inline float kBossHudSlideDistance = 70.0f;
	static inline float kBossHpBlinkTime = 0.55f;
	static inline float kBossHpBlinkFrequency = 7.0f;
	static inline NemoEngine::Vector3 kBossHpColorMultiplier = { 1.15f, 0.65f, 0.65f };
	static inline float kOperationUiIdleDelay = 1.4f;
	static inline float kOperationUiActiveAlpha = 0.28f;
	static inline float kOperationUiFadeSpeed = 4.0f;

	//=============ヒットストップ=============

	float hitStopTimer_ = 0.0f;
	bool isBossIntroCameraActive_ = false;
	static inline float kHitStopDuration = 0.06f;

	//=============ゲームオーバー=============

	bool isGameOver_ = false;
	bool isGameOverMaSePlayed_ = false;
	bool isGameOverKeSePlayed_ = false;
	float gameOverFadeTime_ = 0.0f;
	float deathGameOverWaitTime_ = 0.0f;
	NemoEngine::Sprite gameOverOverlaySprite_;
	NemoEngine::Sprite gameOverMaSprite_;
	NemoEngine::Sprite gameOverKeSprite_;
	NemoEngine::Sprite gameOverKeyboardButtonSprite_;
	NemoEngine::Sprite gameOverPadButtonSprite_;
	static constexpr const char* className = "GameScene";
	static inline float kGameOverFadeDuration = 0.45f;
	static inline float kGameOverMaxAlpha = 0.85f;
	static inline float kDeathGameOverDelay = 0.45f;
	static inline float kGameOverMaDelay = 0.55f;
	static inline float kGameOverKeDelay = 0.82f;
	static inline float kGameOverLetterAppearTime = 0.22f;
	static inline float kGameOverButtonDelay = 1.25f;
	static inline float kGameOverButtonAppearTime = 0.25f;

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
	void UpdateSkyClearEffect();
	void UpdateHud();
	void DrawHud();
	bool HasGameplayInput() const;
	int32_t GetPlayerHudHealthCount() const;
	void StartHitStop();
	void StartGameOver();
	void UpdateGameOver();
	void UpdateGameOverBackground();
	void DrawGameOver();
};
