#pragma once
#include "Engine/Math/Matrix/Matrix.h"
#include "Engine/Math/Vector/Vector.h"
#include "Engine/Math/Quaternion/Quaternion.h"

//トランスフォーム,SRT順
struct Transform {
	Vector3 scale = { 1.0f,1.0f,1.0f };
	Quaternion rotation = { 0.0f,0.0f,0.0f,1.0f };
	Vector3 translate = { 0.0f,0.0f,0.0f };
};

//2Dのトランスフォーム,位置回転サイズの順
struct Transform2D {
	Vector2 scale = { 1.0f,1.0f };
	float rotation = 0.0f;
	Vector2 position = { 0.0f,0.0f };
};


Matrix4x4 MakeAffineMatrix(const Transform& transform);

Matrix4x4 Make2DAffineMatrix(const Transform2D& spriteTransform);
