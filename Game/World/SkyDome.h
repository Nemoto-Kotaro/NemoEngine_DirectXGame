#pragma once
#include "Engine/NemoEngine.h"

class SkyDome {
private:
	NemoEngine::Transform transform_;
	NemoEngine::Model model_;

public:
	void Initialize();
	void Draw();

};

