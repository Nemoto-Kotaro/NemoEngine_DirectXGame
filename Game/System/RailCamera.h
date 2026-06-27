#pragma once
#include "Engine/NemoEngine.h"


class RailCamera :public Camera {
public:
	void Initialize(float windowWidth, float windowHeight) override;
	void Update() override;

	Transform* GetCameraTransformPtr() { return &transform_; };

private:
	static inline float kRotateSpeed = 0.01f;
	static inline float kMoveSpeed = 3.0f;
};


