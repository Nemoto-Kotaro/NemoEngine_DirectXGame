#include <NemoEngine/Math/Math3D/Math3D.h>
#include <cmath>

namespace NemoEngine {

Matrix4x4 MakeFlipYMatrix() {
	return {
		{{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, -1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {0.0f,0.0f,0.0f, 1.0f}}
	};
}


Matrix4x4 MakeTranslateMatrix(const Vector3& translate) {
	return {
		{{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {translate.x, translate.y, translate.z, 1.0f}}
	};
}

Matrix4x4 MakeScaleMatrix(const Vector3& scale) {
	return {
		{{scale.x, 0.0f, 0.0f, 0.0f}, {0.0f, scale.y, 0.0f, 0.0f}, {0.0f, 0.0f, scale.z, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}}
	};
}

Matrix4x4 MakeRotateXMatrix(const float& radian) {
	return {
		{{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, std::cos(radian), std::sin(radian), 0.0f}, {0.0f, -std::sin(radian), std::cos(radian), 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}}
	};
}

Matrix4x4 MakeRotateYMatrix(const float& radian) {
	return {
		{{std::cos(radian), 0.0f, -std::sin(radian), 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {std::sin(radian), 0.0f, std::cos(radian), 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}}
	};
}

Matrix4x4 MakeRotateZMatrix(const float& radian) {
	return {
		{{std::cos(radian), std::sin(radian), 0.0f, 0.0f}, {-std::sin(radian), std::cos(radian), 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}}
	};
}

Matrix4x4 MakeRotatedMatrix(const Vector3& radian) {
	Matrix4x4 matrixRotatedX{
		{{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, cosf(radian.x), sinf(radian.x), 0.0f}, {0.0f, -sinf(radian.x), cosf(radian.x), 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}}
	};

	Matrix4x4 matrixRotatedY{
		{{cosf(radian.y), 0.0f, -sinf(radian.y), 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {sinf(radian.y), 0.0f, cosf(radian.y), 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}}
	};

	Matrix4x4 matrixRotatedZ{
		{{cosf(radian.z), sinf(radian.z), 0.0f, 0.0f}, {-sinf(radian.z), cosf(radian.z), 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}}
	};

	Matrix4x4 result = MatrixMath::Multiply(matrixRotatedX, matrixRotatedY);
	return MatrixMath::Multiply(result, matrixRotatedZ);
}

Matrix4x4 MakeRotateMatrix(const Quaternion& q) {
	Quaternion n = QuaternionMath::Normalize(q);

	float x = n.x;
	float y = n.y;
	float z = n.z;
	float w = n.w;

	Matrix4x4 m{};

	m.m[0][0] = 1.0f - 2.0f * (y * y + z * z);
	m.m[0][1] = 2.0f * (x * y + z * w);
	m.m[0][2] = 2.0f * (x * z - y * w);
	m.m[0][3] = 0.0f;

	m.m[1][0] = 2.0f * (x * y - z * w);
	m.m[1][1] = 1.0f - 2.0f * (x * x + z * z);
	m.m[1][2] = 2.0f * (y * z + x * w);
	m.m[1][3] = 0.0f;

	m.m[2][0] = 2.0f * (x * z + y * w);
	m.m[2][1] = 2.0f * (y * z - x * w);
	m.m[2][2] = 1.0f - 2.0f * (x * x + y * y);
	m.m[2][3] = 0.0f;

	m.m[3][0] = 0.0f;
	m.m[3][1] = 0.0f;
	m.m[3][2] = 0.0f;
	m.m[3][3] = 1.0f;

	return m;
}

Matrix4x4 MakeAffineMatrix(const Vector3& scale, const  Vector3& radian, const  Vector3& translate) {
	float rotatedXCos = std::cos(radian.x);
	float rotatedXSin = std::sin(radian.x);
	float rotatedYCos = std::cos(radian.y);
	float rotatedYSin = std::sin(radian.y);
	float rotatedZCos = std::cos(radian.z);
	float rotatedZSin = std::sin(radian.z);

	Matrix4x4 result = {
		{{scale.x * (rotatedYCos * rotatedZCos), scale.x * (rotatedYCos * rotatedZSin), scale.x * (-rotatedYSin), 0.0f},
		 {scale.y * (rotatedXSin * rotatedYSin * rotatedZCos - rotatedXCos * rotatedZSin), scale.y * (rotatedXSin * rotatedYSin * rotatedZSin + rotatedXCos * rotatedZCos),
		  scale.y * (rotatedXSin * rotatedYCos), 0.0f},
		 {scale.z * (rotatedXCos * rotatedYSin * rotatedZCos + rotatedXSin * rotatedZSin), scale.z * (rotatedXCos * rotatedYSin * rotatedZSin - rotatedXSin * rotatedZCos),
		  scale.z * (rotatedXCos * rotatedYCos), 0.0f},
		 {translate.x, translate.y, translate.z, 1.0f}}
	};

	return result;
}


Matrix4x4 MakeAffineMatrix(const Vector3& scale, const  Quaternion& radian, const Vector3& translate) {
	Quaternion q = QuaternionMath::Normalize(radian);

	float x = q.x;
	float y = q.y;
	float z = q.z;
	float w = q.w;

	Matrix4x4 m{};

	// --- 回転行列（Quaternion→Matrix）---

	m.m[0][0] = (1.0f - 2.0f * (y * y + z * z)) * scale.x;
	m.m[0][1] = (2.0f * (x * y + z * w)) * scale.x;
	m.m[0][2] = (2.0f * (x * z - y * w)) * scale.x;
	m.m[0][3] = 0.0f;

	m.m[1][0] = (2.0f * (x * y - z * w)) * scale.y;
	m.m[1][1] = (1.0f - 2.0f * (x * x + z * z)) * scale.y;
	m.m[1][2] = (2.0f * (y * z + x * w)) * scale.y;
	m.m[1][3] = 0.0f;

	m.m[2][0] = (2.0f * (x * z + y * w)) * scale.z;
	m.m[2][1] = (2.0f * (y * z - x * w)) * scale.z;
	m.m[2][2] = (1.0f - 2.0f * (x * x + y * y)) * scale.z;
	m.m[2][3] = 0.0f;

	// --- 平行移動 ---
	m.m[3][0] = translate.x;
	m.m[3][1] = translate.y;
	m.m[3][2] = translate.z;
	m.m[3][3] = 1.0f;

	return m;
}

Matrix4x4 MakePerspectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip) {
	Matrix4x4 result = {
		{
			{1.0f / (std::tanf(fovY / 2.0f) * aspectRatio),0.0f,0.0f,0.0f},
			{0.0f,1.0f / std::tanf(fovY / 2.0f),0.0f,0.0f},
			{0.0f,0.0f,farClip / (farClip - nearClip) ,1.0f},
			{0.0f,0.0f,-nearClip * farClip / (farClip - nearClip),0.0f,},
		}
	};

	return result;
}

Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip) {
	Matrix4x4 result = {
		{
			{2.0f / (right - left), 0.0f, 0.0f, 0.0f},
			{0.0f, 2.0f / (top - bottom), 0.0f, 0.0f},
			{0.0f, 0.0f, 1.0f / (farClip - nearClip), 0.0f},
			{
				(left + right) / (left - right),
				(top + bottom) / (bottom - top),
				nearClip / (nearClip - farClip),
				1.0f
			}
		}
	};

	return result;
}

Matrix4x4 MakeViewportMatrix(float left, float top, float width, float height, float minDepth, float maxDepth) {
	Matrix4x4 result = {
		{
			{width / 2.0f,0.0f,0.0f,0.0f},
			{0.0f,-height / 2.0f,0.0f,0.0f},
			{0.0f,0.0f,maxDepth - minDepth,0.0f},
			{left + width / 2.0f, top + height / 2.0f,minDepth,1.0f},
		}
	};

	return result;
}

Vector3 TransformCoord(const Vector3& v, const Matrix4x4& m) {
	Vector3 result;

	result.x = v.x * m.m[0][0] + v.y * m.m[1][0] + v.z * m.m[2][0] + m.m[3][0];
	result.y = v.x * m.m[0][1] + v.y * m.m[1][1] + v.z * m.m[2][1] + m.m[3][1];
	result.z = v.x * m.m[0][2] + v.y * m.m[1][2] + v.z * m.m[2][2] + m.m[3][2];
	float w = v.x * m.m[0][3] + v.y * m.m[1][3] + v.z * m.m[2][3] + m.m[3][3];

	if (w != 0.0f) {
		result.x /= w;
		result.y /= w;
		result.z /= w;
	}

	return result;
}


Matrix4x4 MakeWorldViewProjectionMatrix(const Matrix4x4& worldMatrix, const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix) {
	return MatrixMath::Multiply(worldMatrix, MatrixMath::Multiply(viewMatrix, projectionMatrix));
}


Vector3 GetWorldPosition(const Matrix4x4& m) {
	return Vector3(m.m[3][0], m.m[3][1], m.m[3][2]);
}


Vector3 Project(const Vector3& worldPos, float viewportX, float viewportY, float viewportWidth, float viewportHeight, const Matrix4x4& viewProjection) {
	Matrix4x4 viewportMat = MakeViewportMatrix(viewportX, viewportY, viewportWidth, viewportHeight, 0.0f, 1.0f);
	return TransformCoord(TransformCoord(worldPos, viewProjection), viewportMat);
}


} // namespace NemoEngine