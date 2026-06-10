#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "Enemy.h"
#include "Engine/AI/BehaviorTree/BehaviorTree.h"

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

	float values[3];

	Model model1;
	Transform trans1;
	Vector3 rot1;

	Transform trans2;
	Vector3 rot2;
	Vector4 color;

	Transform trans3;
	Vector3 rot3;
	Vector4 color3;
#ifdef USE_IMGUI
	BTEditor bteditor;
#endif // USE_IMGUI


};

