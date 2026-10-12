#pragma once
#include <NemoEngine/Scene/BaseScene/BaseScene.h>
#include <NemoEngine/NemoEngine.h>
#include "Game/Object/World/SkyDome.h"
#include "Game/Object/World/Ground.h"


class GameScene : public NemoEngine::BaseScene {
public:
private:
	//=============シーン処理=============

	void Initialize() override;
	void Update() override;
	void PostUpdate() override;
	void Draw() override;

	NemoEngine::Object3D model;
	NemoEngine::Object3D model1;
	NemoEngine::Sprite sprite_;
};
