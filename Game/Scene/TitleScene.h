#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"

class TitleScene : public NemoEngine::BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;
};
