#pragma once

struct Vector2 {
	float x;
	float y;


	void operator+=(const Vector2& rhs);
	Vector2 operator+(const Vector2& rhs) const;
	void operator-=(const Vector2& rhs);
	Vector2 operator-(const Vector2& rhs) const;
};


struct Vector3 {
	float x;
	float y;
	float z;

	Vector3(float vx = 0.0f, float vy = 0.0f, float vz = 0.0f) : x(vx), y(vy), z(vz) {};
};


Vector3 operator-(const Vector3& v);
Vector3 operator+(const Vector3& lhs, const Vector3& rhs);
Vector3 operator-(const Vector3& lhs, const Vector3& rhs);

Vector3 operator*(const Vector3& v, float num);
Vector3 operator*(float num, const Vector3& v);

Vector3 operator/(const Vector3& v, float num);

Vector3& operator+=(Vector3& lhs, const Vector3& rhs);
Vector3& operator-=(Vector3& lhs, const Vector3& rhs);

Vector3& operator*=(Vector3& v, float num);
Vector3& operator/=(Vector3& v, float num);

namespace Vector3Math{
	float Dot(const Vector3& v1, const Vector3& v2);
	float Length(const Vector3& v);
	float LengthSq(const Vector3& v);
	Vector3 Normalize(const Vector3& v);
	Vector3 Cross(const Vector3& v1, const Vector3& v2);
}// namespace VectorMath

struct Vector4 {
	float x;
	float y;
	float z;
	float w;
};



