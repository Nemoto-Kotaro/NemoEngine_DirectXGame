#define FIX_CAMERA_PROJECTION_TRANSPOSE
#include <NemoEngine/Graphics/Camera/Camera.h>
#include <cassert>
#include <NemoEngine/NemoEngine.h>

namespace NemoEngine {

void Camera::Initialize(float resolutionWidth, float resolutionHeight) {
	assert(resolutionWidth > 0.0f && resolutionHeight > 0.0f);
	renderResolution_ = { resolutionWidth, resolutionHeight };
	SetPerspective(0.80f, resolutionWidth / resolutionHeight, 0.1f, 200.0f);
	SetOrthographic(0.0f, 0.0f, resolutionWidth, resolutionHeight, -100.0f, 100.0f);
	transform_ = Transform{ {1.0f,1.0f,1.0f},QuaternionMath::Identity(),{0.0f,0.0f,-10.0f} };

	viewport2DMatrix_ = MakeViewportMatrix(0.0f, 0.0f, renderResolution_.x, renderResolution_.y, 0.0f, 1.0f);

#ifdef NEMO_DEV_TOOLS
	axisModel = NemoEngine::ModelLoad("Resources/axis/axis.obj");
#endif // NEMO_DEV_TOOLS

}

void Camera::UpdateMatrix() {
	UpdateAxis();

	Transform renderTransform = transform_;
	renderTransform.translate += shakeOffset_;
	cameraMatrix_ = MakeAffineMatrix(renderTransform.scale, renderTransform.rotation, renderTransform.translate);
	viewMatrix_ = MatrixMath::Inverse(cameraMatrix_);
	projection2DMatrix_ = MakeOrthographicMatrix(camera2d_.left, camera2d_.top, camera2d_.right, camera2d_.bottom, camera2d_.nearClip, camera2d_.farClip);
	assert(camera3d_.nearClip > 0.0f);
	projection3DMatrix_ = MakePerspectiveFovMatrix(camera3d_.fovY, camera3d_.aspectRatio, camera3d_.nearClip, camera3d_.farClip);
	viewProjection2DMatrix_ = projection2DMatrix_;
	viewProjection3DMatrix_ = MatrixMath::Multiply(viewMatrix_, projection3DMatrix_);
}

// ============================================================
// カメラシェイク
// ============================================================

void Camera::StartShake(float duration, const Vector3& amplitude, float frequency) {
	shakeDuration_ = duration;
	shakeRemainingTime_ = duration;
	shakeAmplitude_ = amplitude;
	shakeFrequency_ = frequency;
	shakeUpdateTimer_ = 0.0f;
	shakeOffset_ = {};
}

void Camera::StopShake() {
	shakeRemainingTime_ = 0.0f;
	shakeOffset_ = {};
}

void Camera::UpdateShake() {
	if (shakeRemainingTime_ <= 0.0f || shakeDuration_ <= 0.0f || shakeFrequency_ <= 0.0f) {
		shakeOffset_ = {};
		return;
	}

	const float deltaTime = GetDeltaTime();
	shakeRemainingTime_ = (std::max)(0.0f, shakeRemainingTime_ - deltaTime);
	if (shakeRemainingTime_ <= 0.0f) {
		StopShake();
		return;
	}
	shakeUpdateTimer_ -= deltaTime;

	if (shakeUpdateTimer_ > 0.0f) {
		return;
	}

	const float intensity = shakeRemainingTime_ / shakeDuration_;
	const Vector3 localOffset = {
		Random(-shakeAmplitude_.x, shakeAmplitude_.x) * intensity,
		Random(-shakeAmplitude_.y, shakeAmplitude_.y) * intensity,
		Random(-shakeAmplitude_.z, shakeAmplitude_.z) * intensity,
	};
	shakeOffset_ = QuaternionMath::RotateVector(transform_.rotation, localOffset);
	shakeUpdateTimer_ = 1.0f / shakeFrequency_;
}

#ifdef NEMO_DEV_TOOLS

void Camera::DrawAxis() {
	axisTransform.rotation = transform_.rotation;
	Transform drawAxisTransform = axisTransform;
	NemoEngine::DrawModel2D(axisModel, drawAxisTransform);
}

#endif // NEMO_DEV_TOOLS

void Camera::UpdateAxis() {
	Quaternion q = QuaternionMath::Normalize(transform_.rotation);
	axis_.forward = QuaternionMath::RotateVector(q, { 0.0f, 0.0f, 1.0f });
	axis_.right = QuaternionMath::RotateVector(q, { 1.0f, 0.0f, 0.0f });
	axis_.up = QuaternionMath::RotateVector(q, { 0.0f, 1.0f, 0.0f });
}

Vector2 Camera::WorldToScreen(const Vector3& worldPos) const {
	Vector3 positionScreen = Project(worldPos, 0.0f, 0.0f, renderResolution_.x, renderResolution_.y, viewProjection3DMatrix_);
	return { positionScreen.x,positionScreen.y };
}

} // namespace NemoEngine
