#include "DebugCamera.h"
#include "Engine/Engine.h"
#include "Engine/Logger/Logger.h"

void DebugCamera::Initialize(float windowWidth, float windowHeight) {
	Camera::Initialize(windowWidth, windowHeight);

	Matrix4x4 cameraMatrix = MakeAffineMatrix(transform_);

	cameraAxis_ = {
		{ cameraMatrix.m[0][0] ,cameraMatrix.m[0][1],cameraMatrix.m[0][2] },
		{ cameraMatrix.m[1][0] ,cameraMatrix.m[1][1],cameraMatrix.m[1][2] },
		 { cameraMatrix.m[2][0] ,cameraMatrix.m[2][1],cameraMatrix.m[2][2] } };

}

void DebugCamera::Update() {

	//MTで使っていたのを移植

	if (OriginalEngine::GetInput().IsMousePress(MouseRight)) {
		Vector2 mouseMove = OriginalEngine::GetInput().GetMouseMovement();

		if (OriginalEngine::GetInput().IsKeyPress(DIK_LSHIFT)) {
			if (!isRotating_) {
				Quaternion qYaw = QuaternionMath::AxisAngle({ 0.0f,1.0f,0.0f }, -mouseMove.x * 0.001f);
				Quaternion qPitch = QuaternionMath::AxisAngle({ 1.0f,0.0f,0.0f }, -mouseMove.y * 0.001f);

				// ※順番重要：ローカル回転として積む
				transform_.rotation = QuaternionMath::Normalize(QuaternionMath::Multiply(qYaw, transform_.rotation));

				transform_.rotation = QuaternionMath::Normalize(QuaternionMath::Multiply(transform_.rotation, qPitch));
			}
		} else {
			transform_.translate += cameraAxis_.up * -mouseMove.y * 0.004f;
			transform_.translate += cameraAxis_.forward * mouseMove.x * 0.004f;
		}
	}

	float value = OriginalEngine::GetInput().GetMouseScroll();
	if (value != 0.0f) {
		transform_.translate += cameraAxis_.right * float(value) * 0.004f;
	}

	//XYZと+-で押した方向にくるッと回転
	if (OriginalEngine::GetInput().IsComboTrigger(DIK_X, DIK_SEMICOLON)) {
		targetRot_ = QuaternionMath::LookRotation({ 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f });
		isRotating_ = true;
	} else if (OriginalEngine::GetInput().IsComboTrigger(DIK_X, DIK_MINUS)) {
		targetRot_ = QuaternionMath::LookRotation({ -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f });
		isRotating_ = true;
	} else if (OriginalEngine::GetInput().IsComboTrigger(DIK_Y, DIK_SEMICOLON)) {
		targetRot_ = QuaternionMath::LookRotation({ 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f });
		isRotating_ = true;
	} else if (OriginalEngine::GetInput().IsComboTrigger(DIK_Y, DIK_MINUS)) {
		targetRot_ = QuaternionMath::LookRotation({ 0.0f,-1.0f, 0.0f }, { 0.0f, 0.0f,1.0f });
		isRotating_ = true;
	} else if (OriginalEngine::GetInput().IsComboTrigger(DIK_Z, DIK_SEMICOLON)) {
		targetRot_ = QuaternionMath::LookRotation({ 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f });
		isRotating_ = true;
	} else if (OriginalEngine::GetInput().IsComboTrigger(DIK_Z, DIK_MINUS)) {
		targetRot_ = QuaternionMath::LookRotation({ 0.0f, 0.0f,-1.0f }, { 0.0f, 1.0f, 0.0f });
		isRotating_ = true;
	}

	//永遠に追従しても困るので
	if (isRotating_) {
		float t = 1.0f - exp(-10.0f * OriginalEngine::GetTimeManger()->GetDeltaTime());
		transform_.rotation = QuaternionMath::Slerp(transform_.rotation, targetRot_, t);

		if (QuaternionMath::Dot(transform_.rotation, targetRot_) > 0.9999f) {
			transform_.rotation = targetRot_;
			isRotating_ = false;
			Logger::Log("ChangeAxis\n");
		}
	}

	Matrix4x4 cameraMatrix = MakeRotateMatrix(transform_.rotation);

	cameraAxis_ = {
		{ cameraMatrix.m[0][0] ,cameraMatrix.m[0][1],cameraMatrix.m[0][2] },
		{ cameraMatrix.m[1][0] ,cameraMatrix.m[1][1],cameraMatrix.m[1][2] },
		 { cameraMatrix.m[2][0] ,cameraMatrix.m[2][1],cameraMatrix.m[2][2] } };
}