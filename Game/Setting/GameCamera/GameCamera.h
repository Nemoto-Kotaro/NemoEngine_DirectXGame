#pragma once
#include "Engine/NemoEngine.h"

class GameCamera :public Camera {
public:
	void Initialize(float windowWidth, float windowHeight)override;
	void Update() override;


};

