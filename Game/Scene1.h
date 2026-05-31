#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"

class Scene1 : public BaseScene{
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	Sprite sprite;
	Texture uvCheckerTexture = NemoEngine::TextureLoad("resources/uvChecker.png");
	Texture monsterBallTexture = NemoEngine::TextureLoad("resources/monsterBall.png");

	Transform transform;

	bool useMonsterBall = false;
};

