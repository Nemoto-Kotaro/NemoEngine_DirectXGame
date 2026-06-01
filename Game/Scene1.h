#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"

class Scene1 : public BaseScene{
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	Texture uvCheckerTexture ;
	Texture monsterBallTexture;
	Texture treeTexture;

	Transform triangle1;
	Vector3 rotateEdit1 = {0.0f,0.0f,0.0f};
	Vector4 color1 = { 1.0f,1.0f,1.0f,1.0f };
	Texture texture1;

	Transform triangle2;
	Vector3 rotateEdit2 = { 0.0f,0.0f,0.0f };
	Vector4 color2 = {1.0f,1.0f,1.0f,1.0f};
	Texture texture2;

};

