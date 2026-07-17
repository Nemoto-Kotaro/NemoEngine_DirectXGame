#pragma once


namespace NemoEngine {

struct Matrix4x4 {
	float m[4][4];
};

Matrix4x4 operator+(const Matrix4x4& lhs, const Matrix4x4& rhs);
Matrix4x4 operator-(const Matrix4x4& lhs, const Matrix4x4& rhs);
Matrix4x4 operator*(const Matrix4x4& lhs, const Matrix4x4& rhs);

Matrix4x4& operator+=(Matrix4x4& lhs, const Matrix4x4& rhs);
Matrix4x4& operator-=(Matrix4x4& lhs, const Matrix4x4& rhs);
Matrix4x4& operator*=(Matrix4x4& lhs, const Matrix4x4& rhs);

Matrix4x4 operator-(const Matrix4x4& m);


namespace MatrixMath {
	Matrix4x4 Add(const Matrix4x4& m1, const Matrix4x4& m2);
	Matrix4x4 Subtract(const Matrix4x4& m1, const Matrix4x4& m2);
	Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2);
	Matrix4x4 Inverse(const Matrix4x4& m);
	Matrix4x4 Transpose(const Matrix4x4& m);
	Matrix4x4 MakeIdentity4x4();
}; // namespace MatrixMath

} // namespace NemoEngine