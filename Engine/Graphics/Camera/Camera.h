#pragma once
#include "Engine/Math/Math.h"
#include <cstdint>
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"
#include "Engine/Assets/Model/Model.h"


namespace NemoEngine {

struct CameraAxis {
	Vector3 forward;
	Vector3 up;
	Vector3 right;
};

class Camera {
public:
	//3d用data
	struct PerspectiveData {
		float fovY = 0.80f;
		float aspectRatio = 16.0f / 9.0f;
		float nearClip = 0.1f;
		float farClip = 1000.0f;
	};

	//2d用data
	struct OrthographicData {
		float left = 0.0f;
		float top = 0.0f;
		float right = 1280.0f;
		float bottom = 720.0f;
		float nearClip = 0.1f;
		float farClip = 100.0f;
	};


private:
	//基準となる2d空間のサイズ
	const Vector2 kTargetResolution = { 1280.0f, 720.0f };

	Transform initialTransform_ = { {1.0f,1.0f,1.0f}, QuaternionMath::Identity() ,{ 0.0f,0.0f,-10.0f } };

	PerspectiveData camera3d_;
	OrthographicData camera2d_;
	CameraAxis axis_;

	// ============================================================
	// カメラシェイク
	// ============================================================
	float shakeRemainingTime_ = 0.0f;
	float shakeDuration_ = 0.0f;
	float shakeFrequency_ = 0.0f;
	float shakeUpdateTimer_ = 0.0f;
	Vector3 shakeAmplitude_{};
	Vector3 shakeOffset_{};
public:

	void SetOrthographic(float left, float top, float right, float bottom, float nearClip = 0.1f, float farClip = 100.0f) {
		camera2d_.left = left;
		camera2d_.top = top;
		camera2d_.right = right;
		camera2d_.bottom = bottom;
		camera2d_.nearClip = nearClip;
		camera2d_.farClip = farClip;
	};

	void SetPerspective(float fovY, float aspectRatio, float nearClip = 0.1f, float farClip = 100.0f) {
		camera3d_.fovY = fovY;
		camera3d_.aspectRatio = aspectRatio;
		camera3d_.nearClip = nearClip;
		camera3d_.farClip = farClip;
	};


	const Matrix4x4& GetCameraMatrix() const {
		return cameraMatrix_;
	}

	const Matrix4x4& GetViewMatrix() const {
		return viewMatrix_;
	}

	const Matrix4x4& GetProjection2DMatrix() const {
		return projection2DMatrix_;
	}

	const Matrix4x4& GetProjection3DMatrix() const {
		return projection3DMatrix_;
	}

	const Matrix4x4& GetViewProjection2DMatrix() const {
		return viewProjection2DMatrix_;
	}

	const Matrix4x4& GetViewProjection3DMatrix() const {
		return viewProjection3DMatrix_;
	}

	const CameraAxis& GetAxis() const {
		return axis_;
	}

	const Matrix4x4& Get2DViewportMatrix() const {
		return viewport2DMatrix_;
	}

	const Transform GetInitialTransform() const { return initialTransform_; };

protected:
	Transform transform_ = { {1.0f,1.0f,1.0f}, QuaternionMath::Identity() ,{ 0.0f,0.0f,-10.0f } };
	Vector3 rotationEdit_ = QuaternionMath::ToEuler(transform_.rotation);
	RenderLayer layerMask_ = RenderLayer::Layer_All;

#ifdef _DEBUG

private:

	Model axisModel;
	Transform axisTransform = { {25.0f,25.0f,25.0f} ,{0.0f,0.0f,0.0f,1.0f}, {1200.0f,80.0f,0.0f} };

public:

	void UpdateAxis();
	void DrawAxis();

#endif // _DEBUG

public:

	//継承していく
	virtual ~Camera() = default;

	virtual void UpdateMatrix();
	virtual void Initialize(float windowWidth, float windowHeight);
	virtual void Update() {};
	virtual void PostUpdate() {};

	// ============================================================
	// カメラシェイク
	// ============================================================
	void StartShake(float duration, const Vector3& amplitude, float frequency);
	void StopShake();


public:

	//3d座標をカメラ上の2d座標に変換
	Vector2 WorldToScreen(const Vector3& worldPos) const;

public:
	void SetFarZ(float farZ) { camera3d_.farClip = farZ; }
	void SetFovY(float fov) { camera3d_.fovY = fov; }
	float GetFovY() const { return camera3d_.fovY; }
	void SetTransform(const Transform& transform) { transform_ = transform; };
	const Transform& GetTransform() const { return transform_; };
	const Vector2& Get2DTargetScreenSize()const { return kTargetResolution; };
protected:
	void UpdateShake();

	Matrix4x4 cameraMatrix_;
	Matrix4x4 viewMatrix_;
	Matrix4x4 projection2DMatrix_;
	Matrix4x4 projection3DMatrix_;
	Matrix4x4 viewProjection2DMatrix_;
	Matrix4x4 viewProjection3DMatrix_;
	Matrix4x4 viewport2DMatrix_;
	Vector2 windowSize_;
};



} // namespace NemoEngine
