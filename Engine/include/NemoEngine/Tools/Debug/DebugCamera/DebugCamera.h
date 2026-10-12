#pragma once
#include <NemoEngine/Math/Math.h>
#include <NemoEngine/Graphics/Camera/Camera.h>

namespace NemoEngine {

class DebugCamera : public Camera {
private:

	CameraAxis cameraAxis_;
	Quaternion targetRot_;
	bool isRotating_ = false;

public:
	float yaw_ = 0.0f;
	float pitch_ = 0.0f;
	float distance_ = 10.0f;
	Vector3 pivot_ = {};

	void Initialize(float resolutionWidth, float resolutionHeight) override;
	void Update() override;
	void Reset();
};



} // namespace NemoEngine
