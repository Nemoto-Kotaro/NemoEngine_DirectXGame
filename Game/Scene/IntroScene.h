#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"

class IntroScene : public NemoEngine::BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

	float elapsedTime_ = 0.0f;
	static constexpr float kDuration = 2.0f;
};
