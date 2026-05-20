#pragma once
#include "Engine/Math/Math.h"

class DebugCamera {
private:
	//ローカル回転角
	Vector3 rotation_ = { 0.0f,0.0f,0.0f };
	//ローカル座標
	Vector3 translation_ = { 0.0f,0.0f,-50.0f };

	//ビュー行列
	Matrix4x4 viewMatrix_;
	//射影行列
	Matrix4x4 projectionMatrix_;
public:

	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize();

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();
};

