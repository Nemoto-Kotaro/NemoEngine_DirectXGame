#pragma once
#include "Engine/NemoEngine.h"

class SkyDome {
private:
	Transform transform_;
	Model model_;

public:
	void Initialize();
	void Draw();

};

