#pragma once
#include "Engine/NemoEngine.h"

class Ground {
private:
	Transform transform_;
	Model model_;

public:
	void Initialize();
	void Draw();

};

