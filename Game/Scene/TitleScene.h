#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "Game/World/Ground.h"
#include "Game/World/SkyDome.h"
#include <array>
#include <memory>
#include <optional>

class TitleScene : public NemoEngine::BaseScene {
public:
	~TitleScene() override;

private:
	//=============シーン処理=============

	void Initialize() override;
	void Update() override;
	void Draw() override;
	void RegisterGlobalVariables();
	void ApplyGlobalVariables();
	void SyncGlobalVariables();

	//=============タイトル背景=============

	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<Ground> ground_;
	NemoEngine::Model bossKomaModel_;
	NemoEngine::Model bossKomaHeadModel_;
	std::array<NemoEngine::Transform, 3> bossKomaTransforms_;
	NemoEngine::Transform bossHeadTransform_;
	float cameraTime_ = 0.0f;

	//=============タイトル演出の調整=============

	NemoEngine::Vector3 cameraTarget_ = { 0.0f, 4.8f, 8.0f };
	float cameraOrbitSpeed_ = 0.15f;
	float cameraOrbitAngle_ = 0.38f;
	float cameraDistance_ = 17.2f;
	float cameraHeight_ = 6.2f;
	NemoEngine::Vector3 bossBasePosition_ = { 0.0f, 0.0f, 8.0f };
	float bossSlideSpeed_ = 0.98f;
	float bossSlideAmplitude_ = 2.2f;
	float bossDepthSpeed_ = 0.42f;
	float bossDepthAmplitude_ = 0.7f;
	float bossRotationSpeed_ = 0.45f;

	//=============タイトルUI=============

	NemoEngine::Sprite gameTitleSprite_;
	NemoEngine::Sprite keyboardButtonSprite_;
	NemoEngine::Sprite padButtonSprite_;
	NemoEngine::Vector2 gameTitleOffset_ = { 0.0f, 0.0f };
	NemoEngine::Vector2 keyboardButtonOffset_ = { 0.0f, 0.0f };
	NemoEngine::Vector2 padButtonOffset_ = { 0.0f, 0.0f };
	float gameTitleAlpha_ = 1.0f;
	float keyboardButtonAlpha_ = 1.0f;
	float padButtonAlpha_ = 1.0f;
	float gameTitleBounceSpeed_ = 2.2f;
	float gameTitleBounceAmount_ = 0.025f;
	float buttonBlinkSpeed_ = 3.0f;
	float buttonBlinkMinAlphaRate_ = 0.25f;
	const NemoEngine::Sound* bgm_ = nullptr;
	std::optional<NemoEngine::SoundInstance> bgmInstance_;
	const NemoEngine::Sound* enterSe_ = nullptr;
	float bgmVolume_ = 0.55f;
	float enterSeVolume_ = 0.85f;
	static constexpr const char* className = "TitleScene";
};
