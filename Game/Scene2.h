#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"

class Scene2 : public BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:

	Transform transform;
	float rotateSpeed_ = 0.0f;

};

