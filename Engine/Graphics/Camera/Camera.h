#pragma once
#include "Engine/Math/Math.h"
#include <cstdint>

enum RenderLayer : uint32_t {
	Layer_None = 0,              //どこにも属さない（非表示）
	Layer_Object = 1 << 0,      //<-通常の3Dオブジェクト / 背景など
	Layer_UI = 1 << 1,           //2DのUIやテキスト
	Layer_ImGuiWindow = 1 << 2,  //ImGuiのサブウィンドウ（レンダーテクスチャ用）使うんか？
	Layer_Player = 1 << 3,       //プレイヤー（特殊な処理用）
	Layer_Enemy = 1 << 4,        //敵（特殊な処理用）

	Layer_All = 0xFFFFFFFF //ぜんぶ
};

class Camera {
public:
	//3d用data
	struct PerspectiveData {
		float fovY = 0.45f;
		float aspectRatio = 16.0f / 9.0f;
		float nearClip = 0.1f;
		float farClip = 100.0f;
	};

	//2d用data
	struct OrthographicData {
		float left = 0.0f;
		float top = 0.0f;
		float right = 1280.0f;
		float bottom = 720.0f;

		float nearClip = 0.0f;
		float farClip = 100.0f;
	};

public:

	PerspectiveData camera3d_;
	OrthographicData camera2d_;

	void SetOrthographic(float left, float top, float right, float bottom, float nearClip = 0.0f, float farClip = 100.0f) {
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

	virtual ~Camera() = default;

	virtual void UpdateMatrix();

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


	Transform transform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f } ,{ 0.0f,0.0f,-10.0f } };
	RenderLayer layerMask_ = RenderLayer::Layer_All;
protected:
	Matrix4x4 cameraMatrix_;
	Matrix4x4 viewMatrix_;
	Matrix4x4 projection2DMatrix_;
	Matrix4x4 projection3DMatrix_;
	Matrix4x4 viewProjection2DMatrix_;
	Matrix4x4 viewProjection3DMatrix_;
};

