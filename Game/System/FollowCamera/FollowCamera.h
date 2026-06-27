#pragma once
#include "Engine/NemoEngine.h"

class FollowCamera :public Camera {
public:
	void Initialize(float windowWidth, float windowHeight) override;
	void Update() override;

};

