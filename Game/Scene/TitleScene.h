#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "Game/Object/Boss/Boss.h"
#include "Game/World/Ground.h"
#include "Game/World/SkyDome.h"
#include <memory>

class TitleScene : public NemoEngine::BaseScene {
private:
	//=============シーン処理=============

	void Initialize() override;
	void Update() override;
	void Draw() override;

	//=============タイトル背景=============

	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<Ground> ground_;
	std::unique_ptr<Boss> boss_;
	NemoEngine::Model bossKomaModel_;
	NemoEngine::Model bossKomaHeadModel_;
	NemoEngine::Model bossLeftHandModel_;
	NemoEngine::Model bossRightHandModel_;
	float cameraTime_ = 0.0f;

	//=============タイトル演出の調整=============

	NemoEngine::Vector3 cameraTarget_ = { 0.0f, 3.2f, 8.0f };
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
};
