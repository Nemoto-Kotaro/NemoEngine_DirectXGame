#include "RailCamera.h"
#include "imgui.h"

void RailCamera::Initialize(float windowWidth, float windowHeight) {
	Camera::Initialize(windowWidth, windowHeight);
	SetFarZ(500.0f);

	transform_.translate = {0.0f,10.0f,-10.0f};
}



void RailCamera::Update() {
	Quaternion delta = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), kRotateSpeed * NemoEngine::GetDeltaTime());
	transform_.rotation = transform_.rotation * delta;

	Vector3 forward = QuaternionMath::RotateVector(transform_.rotation,{ 0.0f, 0.0f, 1.0f });
	transform_.translate += forward * (kMoveSpeed * NemoEngine::GetDeltaTime());

#ifdef USE_IMGUI
	ImGui::Begin("RCameraSetting");


	ImGui::DragFloat3("RCameraTrans", &transform_.translate.x, 0.1f);
	if (ImGui::DragFloat3("RCameraRot", &rotationEdit_.x, 0.05f)) {
		transform_.rotation = QuaternionMath::FromEuler(rotationEdit_);
	};


	ImGui::End();
#endif // USE_IMGUI
}