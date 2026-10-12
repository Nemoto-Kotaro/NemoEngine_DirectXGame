#pragma once
#include <NemoEngine/Math/Matrix/Matrix.h>
#include <NemoEngine/Math/Vector/Vector.h>
#include <NemoEngine/Math/Quaternion/Quaternion.h>

//トランスフォーム,SRT順
namespace NemoEngine {

struct Transform {
	Vector3 scale = { 1.0f,1.0f,1.0f };
	Quaternion rotation = { 0.0f,0.0f,0.0f,1.0f };
	Vector3 translate = { 0.0f,0.0f,0.0f };

	static Transform Identity() {
		return Transform(); //初期値のまま返す
	}
};

Transform operator*(const Transform& lhs, const Transform& rhs);

//2Dのトランスフォーム,位置回転サイズの順
struct Transform2D {
	Vector2 scale = { 1.0f,1.0f };
	float rotation = 0.0f;
	Vector2 position = { 0.0f,0.0f };

	static Transform2D Identity() {
		return Transform2D(); //初期値のまま返す
	}
};


Matrix4x4 MakeAffineMatrix(const Transform& transform);

Matrix4x4 Make2DAffineMatrix(const Transform2D& spriteTransform);


} // namespace NemoEngine