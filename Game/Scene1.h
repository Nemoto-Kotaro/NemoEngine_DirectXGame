#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "Enemy.h"
#include "Player.h"
#include "Engine/AI/BehaviorTree/BehaviorTree.h"

class Scene1 : public BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;
private:
	Model model = NemoEngine::ModelLoad("resources/axis/axis.obj");
	Transform transform = {};
	Vector3 rotation = {};
	Texture texture = NemoEngine::TextureLoad("resources/Textures/uvChecker.png");
};

