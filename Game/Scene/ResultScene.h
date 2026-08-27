#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "Game/World/Ground.h"
#include "Game/World/SkyDome.h"
#include <array>
#include <memory>
#include <optional>

class ResultScene : public NemoEngine::BaseScene {
public:
	~ResultScene() override;

private:
	//=============シーン処理=============

	void Initialize() override;
	void Update() override;
	void Draw() override;
	void RegisterGlobalVariables();
	void ApplyGlobalVariables();
	void SyncGlobalVariables();

	//=============クリア演出=============

	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<Ground> ground_;
	NemoEngine::Model komaModel_;
	NemoEngine::Model komaHeadModel_;
	std::array<NemoEngine::Transform, 3> komaTransforms_;
	NemoEngine::Transform headTransform_;
	NemoEngine::Sprite clearKachiSprite_;
	NemoEngine::Sprite clearChiSprite_;
	NemoEngine::Sprite clearKeyboardButtonSprite_;
	NemoEngine::Sprite clearPadButtonSprite_;
	float cameraTime_ = 0.0f;
	float clearUiTime_ = 0.0f;
	const NemoEngine::Sound* bgm_ = nullptr;
	std::optional<NemoEngine::SoundInstance> bgmInstance_;
	const NemoEngine::Sound* clearSe_ = nullptr;
	const NemoEngine::Sound* enterSe_ = nullptr;
	const NemoEngine::Sound* backTitleSe_ = nullptr;
	bool isClearKachiSePlayed_ = false;
	bool isClearChiSePlayed_ = false;
	float bgmVolume_ = 0.55f;
	float clearSeVolume_ = 0.85f;
	float enterSeVolume_ = 0.85f;
	float backTitleSeVolume_ = 0.85f;
	static constexpr const char* className = "ResultScene";
	static inline float kClearKachiDelay = 0.65f;
	static inline float kClearChiDelay = 1.25f;
	static inline float kClearLetterAppearTime = 0.5f;
	static inline float kClearButtonDelay = 2.3f;
	static inline float kClearButtonAppearTime = 0.7f;
};
