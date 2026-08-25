#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "Game/World/Ground.h"
#include "Game/World/SkyDome.h"
#include <array>
#include <memory>

class ResultScene : public NemoEngine::BaseScene {
private:
	//=============シーン処理=============

	void Initialize() override;
	void Update() override;
	void Draw() override;

	//=============クリア演出=============

	std::unique_ptr<SkyDome> skyDome_;
	std::unique_ptr<Ground> ground_;
	NemoEngine::Model komaModel_;
	NemoEngine::Model komaHeadModel_;
	std::array<NemoEngine::Transform, 3> komaTransforms_;
	NemoEngine::Transform headTransform_;
	NemoEngine::Sprite clearOverlaySprite_;
	float cameraTime_ = 0.0f;
};
