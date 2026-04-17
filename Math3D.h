#pragma once
#include "SelfVector3.h"
#include "SelfMatrix4x4.h"

namespace NemotoLibrary {


	Matrix4x4 MakeTranslateMatrix(const Vector3& translate);
	Matrix4x4 MakeScaleMatrix(const Vector3& scale);
	Matrix4x4 MakeRotateXMatrix(const float& radian);
	Matrix4x4 MakeRotateYMatrix(const float& radian);
	Matrix4x4 MakeRotateZMatrix(const float& radian);
	Matrix4x4 MakeRotatedMatrix(const Vector3& radian);
	Matrix4x4 MakeAffineMatrix(Vector3 scale, Vector3 radian, Vector3 translate);
	Matrix4x4 MakePerspectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip);
	Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip);
	Matrix4x4 MakeViewportMatrix(float left, float top, float width, float height, float minDepth, float maxDepth);

	Vector3 TransformCoord(const Vector3& v, const Matrix4x4& m);


}