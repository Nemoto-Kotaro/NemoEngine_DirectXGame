#include <NemoEngine/Tools/Debug/DebugCamera/DebugCamera.h>
#include <NemoEngine/NemoEngine.h>
#include <NemoEngine/Core/Logger/Logger.h>
#include <numbers>
#include <algorithm>

namespace NemoEngine {

void DebugCamera::Initialize(float resolutionWidth, float resolutionHeight) {
	Camera::Initialize(resolutionWidth, resolutionHeight);

	Matrix4x4 cameraMatrix = MakeAffineMatrix(transform_);

	cameraAxis_ = {
		{ cameraMatrix.m[2][0], cameraMatrix.m[2][1], cameraMatrix.m[2][2] }, // forward
		{ cameraMatrix.m[1][0], cameraMatrix.m[1][1], cameraMatrix.m[1][2] }, // up
		{ cameraMatrix.m[0][0], cameraMatrix.m[0][1], cameraMatrix.m[0][2] }, // right
	};

	pivot_ = transform_.translate + cameraAxis_.forward * distance_;
}

void DebugCamera::Reset() {
	transform_ = Camera::GetInitialTransform();
	Matrix4x4 cameraMatrix = MakeAffineMatrix(transform_);

	cameraAxis_ = {
		{ cameraMatrix.m[2][0], cameraMatrix.m[2][1], cameraMatrix.m[2][2] }, // forward
		{ cameraMatrix.m[1][0], cameraMatrix.m[1][1], cameraMatrix.m[1][2] }, // up
		{ cameraMatrix.m[0][0], cameraMatrix.m[0][1], cameraMatrix.m[0][2] }, // right
	};

	pivot_ = transform_.translate + cameraAxis_.forward * distance_;
	yaw_ = 0.0f;
	pitch_ = 0.0f;
	distance_ = 10.0f;
}

void DebugCamera::Update() {

	if (NemoEngine::IsMousePress(MouseRight)) {
		Vector2 mouseMove = NemoEngine::GetMouseMovement();

		if (NemoEngine::IsKeyPress(DIK_LSHIFT)) {
			// pivot中心オービット
			if (!isRotating_) {
				yaw_ += -mouseMove.x * 0.001f;
				pitch_ += -mouseMove.y * 0.001f;
				pitch_ = std::clamp(pitch_,
					-std::numbers::pi_v<float> / 2.0f + 0.01f,
					std::numbers::pi_v<float> / 2.0f - 0.01f);

				Quaternion qY = QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, yaw_);
				Quaternion qP = QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, pitch_);
				transform_.rotation = QuaternionMath::Normalize(QuaternionMath::Multiply(qY, qP));

				// pivot中心にカメラ位置を更新
				Matrix4x4 m = MakeRotateMatrix(transform_.rotation);
				cameraAxis_ = {
					{ m.m[2][0], m.m[2][1], m.m[2][2] },
					{ m.m[1][0], m.m[1][1], m.m[1][2] },
					{ m.m[0][0], m.m[0][1], m.m[0][2] },
				};
				transform_.translate = pivot_ + cameraAxis_.forward * -distance_;
			}
		} else {
			if (!isRotating_) {
				transform_.translate += cameraAxis_.up * -mouseMove.y * 0.004f;
				transform_.translate += cameraAxis_.right * mouseMove.x * 0.004f;
			}
		}
	}

	// スクロール：カメラが向いてる方向に前後移動
	float value = NemoEngine::GetMouseScroll();
	if (value != 0.0f) {
		transform_.translate += cameraAxis_.forward * float(value) * 0.004f;
		pivot_ = transform_.translate + cameraAxis_.forward * distance_;
	}

	// 軸スナップ
	if (NemoEngine::IsComboTrigger(DIK_X, DIK_SEMICOLON)) {
		targetRot_ = QuaternionMath::LookRotation({ 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f });
		isRotating_ = true;
	} else if (NemoEngine::IsComboTrigger(DIK_X, DIK_MINUS)) {
		targetRot_ = QuaternionMath::LookRotation({ -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f });
		isRotating_ = true;
	} else if (NemoEngine::IsComboTrigger(DIK_Y, DIK_SEMICOLON)) {
		targetRot_ = QuaternionMath::LookRotation({ 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f });
		isRotating_ = true;
	} else if (NemoEngine::IsComboTrigger(DIK_Y, DIK_MINUS)) {
		targetRot_ = QuaternionMath::LookRotation({ 0.0f,-1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f });
		isRotating_ = true;
	} else if (NemoEngine::IsComboTrigger(DIK_Z, DIK_SEMICOLON)) {
		targetRot_ = QuaternionMath::LookRotation({ 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f });
		isRotating_ = true;
	} else if (NemoEngine::IsComboTrigger(DIK_Z, DIK_MINUS)) {
		targetRot_ = QuaternionMath::LookRotation({ 0.0f, 0.0f,-1.0f }, { 0.0f, 1.0f, 0.0f });
		isRotating_ = true;
	}

	if (isRotating_) {
		float t = 1.0f - exp(-10.0f * NemoEngine::GetDeltaTime());
		transform_.rotation = QuaternionMath::Slerp(transform_.rotation, targetRot_, t);

		if (QuaternionMath::Dot(transform_.rotation, targetRot_) > 0.9999f) {
			transform_.rotation = targetRot_;
			isRotating_ = false;

			Matrix4x4 m = MakeRotateMatrix(targetRot_);
			pitch_ = std::asin(std::clamp(-m.m[2][1], -1.0f, 1.0f));
			yaw_ = std::atan2(m.m[2][0], m.m[2][2]);

			// pivotを同期
			Logger::Log("ChangeAxis\n");
		}
	}

	// cameraAxis_更新
	Matrix4x4 cameraMatrix = MakeRotateMatrix(transform_.rotation);
	cameraAxis_ = {
		{ cameraMatrix.m[2][0], cameraMatrix.m[2][1], cameraMatrix.m[2][2] },
		{ cameraMatrix.m[1][0], cameraMatrix.m[1][1], cameraMatrix.m[1][2] },
		{ cameraMatrix.m[0][0], cameraMatrix.m[0][1], cameraMatrix.m[0][2] },
	};


	pivot_ = transform_.translate + cameraAxis_.forward * distance_;
}

} // namespace NemoEngine
