
#pragma once
#include <NemoEngine/Math/Matrix/Matrix.h>
#include <NemoEngine/Math/Vector/Vector.h>
#include <NemoEngine/Math/Quaternion/Quaternion.h>



namespace NemoEngine {

Matrix4x4 MakeFlipYMatrix();
Matrix4x4 MakeTranslateMatrix(const Vector3& translate);
Matrix4x4 MakeScaleMatrix(const Vector3& scale);
Matrix4x4 MakeRotateXMatrix(const float& radian);
Matrix4x4 MakeRotateYMatrix(const float& radian);
Matrix4x4 MakeRotateZMatrix(const float& radian);
Matrix4x4 MakeRotatedMatrix(const Vector3& radian);
Matrix4x4 MakeRotateMatrix(const Quaternion& q);
Matrix4x4 MakeAffineMatrix(const Vector3& scale, const  Vector3& radian, const  Vector3& translate);
Matrix4x4 MakeAffineMatrix(const Vector3& scale, const  Quaternion& radian, const Vector3& translate);
Matrix4x4 MakePerspectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip);
Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip);
Matrix4x4 MakeViewportMatrix(float left, float top, float width, float height, float minDepth, float maxDepth);
Matrix4x4 MakeWorldViewProjectionMatrix(const Matrix4x4& worldMatrix, const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix);

Vector3 TransformCoord(const Vector3& v, const Matrix4x4& m);
Vector3 GetWorldPosition(const Matrix4x4& m);
Vector3 Project(const Vector3& worldPos,float viewportX, float viewportY, float viewportWidth, float viewportHeight,const Matrix4x4& viewProjection);

} // namespace NemoEngine