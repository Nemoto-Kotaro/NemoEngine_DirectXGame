#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "Enemy.h"

class Scene1 : public BaseScene{
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	Enemy enemy;

	Model model;
	Transform trans;
	Vector3 rot;


	Model model1;
	Transform trans1;
	Vector3 rot1;

	Transform trans2;
	Vector3 rot2;
	Vector4 color;
};

