#pragma once
#include <NemoEngine/NemoEngine.h>

class Ground {
private:
	NemoEngine::Transform transform_;
	NemoEngine::Model model_;

public:
	void Initialize();
	void Draw();

};

