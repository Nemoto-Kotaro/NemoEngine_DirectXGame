#include "Vector.h"
#include <cmath>


void Vector2::operator+=(const Vector2& rhs) {
	x += rhs.x;
	y += rhs.y;
}

Vector2 Vector2::operator+(const Vector2& rhs) const {
	return { x + rhs.x, y + rhs.y };
}


void Vector2::operator-=(const Vector2& rhs) {
	x -= rhs.x;
	y -= rhs.y;
}

Vector2 Vector2::operator-(const Vector2& rhs) const {
	return { x - rhs.x, y- rhs.y };
}


//=======================================
// SelfVec3
//=======================================

Vector3 operator-(const Vector3& v) {
	return {
		-v.x,
		-v.y,
		-v.z
	};
}

Vector3 operator+(const Vector3& lhs, const Vector3& rhs) {
	return {
		lhs.x + rhs.x,
		lhs.y + rhs.y,
		lhs.z + rhs.z
	};
}

Vector3 operator-(const Vector3& lhs, const Vector3& rhs) {
	return {
		lhs.x - rhs.x,
		lhs.y - rhs.y,
		lhs.z - rhs.z
	};
}

Vector3 operator*(const Vector3& v, float num) {
	return {
		v.x * num,
		v.y * num,
		v.z * num
	};
}

Vector3 operator*(float num, const Vector3& v) {
	return {
		v.x * num,
		v.y * num,
		v.z * num
	};
}

Vector3 operator/(const Vector3& v, float num) {
	return {
		v.x / num,
		v.y / num,
		v.z / num
	};
}

Vector3& operator+=(Vector3& lhs, const Vector3& rhs) {
	lhs.x += rhs.x;
	lhs.y += rhs.y;
	lhs.z += rhs.z;
	return lhs;
}

Vector3& operator-=(Vector3& lhs, const Vector3& rhs) {
	lhs.x -= rhs.x;
	lhs.y -= rhs.y;
	lhs.z -= rhs.z;
	return lhs;
}

Vector3& operator*=(Vector3& v, float num) {
	v.x *= num;
	v.y *= num;
	v.z *= num;
	return v;
}

Vector3& operator/=(Vector3& v, float num) {
	v.x /= num;
	v.y /= num;
	v.z /= num;
	return v;
}



namespace Vector3Math {
	float Dot(const Vector3& v1, const Vector3& v2) {
		return { v1.x * v2.x + v1.y * v2.y + v1.z * v2.z };
	}

	float Length(const Vector3& v) {
		return  std::sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
	}

	float LengthSq(const Vector3& v) {
		return  v.x * v.x + v.y * v.y + v.z * v.z;
	}

	Vector3 Normalize(const Vector3& v) {
		float len = Length(v);
		if (len != 0.0f) {
			return v * (1.0f / len);
		}

		return { 0.0f,0.0f,0.0f };
	}

	Vector3 Cross(const Vector3& v1, const Vector3& v2) {
		return { v1.y * v2.z - v1.z * v2.y, v1.z * v2.x - v1.x * v2.z, v1.x * v2.y - v1.y * v2.x };
	}
}