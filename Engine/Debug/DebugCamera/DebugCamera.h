#pragma once
#include "Engine/Math/Math.h"
#include "Engine/Graphics/Camera/Camera.h"

class DebugCamera : public Camera {
private:

	CameraAxis cameraAxis_;
	Quaternion targetRot_;
	bool isRotating_ = false;

public:

	void Initialize(float windowWidth, float windowHeight) override;
	void Update() override;
};

