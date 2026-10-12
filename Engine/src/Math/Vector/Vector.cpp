#include <NemoEngine/Math/Vector/Vector.h>
#include <cmath>
#include <algorithm>


namespace NemoEngine {

Vector2 operator-(const Vector2& v) {
	return {
		-v.x,
		-v.y
	};
}

Vector2 operator+(const Vector2& lhs, const Vector2& rhs) {
	return {
		lhs.x + rhs.x,
		lhs.y + rhs.y
	};
}

Vector2 operator-(const Vector2& lhs, const Vector2& rhs) {
	return {
		lhs.x - rhs.x,
		lhs.y - rhs.y
	};
}

Vector2 operator*(const Vector2& lhs, const Vector2& rhs) {
	return {
		lhs.x * rhs.x,
		lhs.y * rhs.y
	};
}

Vector2 operator*(const Vector2& v, float num) {
	return {
		v.x * num,
		v.y * num
	};
}

Vector2 operator*(float num, const Vector2& v) {
	return {
		v.x * num,
		v.y * num
	};
}

Vector2 operator/(const Vector2& v, float num) {
	return {
		v.x / num,
		v.y / num
	};
}

Vector2& operator+=(Vector2& lhs, const Vector2& rhs) {
	lhs.x += rhs.x;
	lhs.y += rhs.y;
	return lhs;
}

Vector2& operator-=(Vector2& lhs, const Vector2& rhs) {
	lhs.x -= rhs.x;
	lhs.y -= rhs.y;
	return lhs;
}

Vector2& operator*=(Vector2& v, float num) {
	v.x *= num;
	v.y *= num;
	return v;
}

Vector2& operator/=(Vector2& v, float num) {
	v.x /= num;
	v.y /= num;
	return v;
}


namespace Vector2Math {
	float Distance(const Vector2& a, const Vector2& b) {
		float dx = a.x - b.x;
		float dy = a.y - b.y;
		return std::sqrt(dx * dx + dy * dy);
	}

	float DistanceSq(const Vector2& a, const Vector2& b) {
		float dx = a.x - b.x;
		float dy = a.y - b.y;
		return dx * dx + dy * dy;
	}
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

Vector3 operator*(const Vector3& lhs, const Vector3& rhs) {
	return {
		lhs.x * rhs.x,
		lhs.y * rhs.y,
		lhs.z * rhs.z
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

	Vector3 NormalizeWithFallback(const Vector3& v, const Vector3& fallback) {
		constexpr float kMinimumLengthSq = 0.0001f;
		if (LengthSq(v) > kMinimumLengthSq) {
			return Normalize(v);
		}

		return Normalize(fallback);
	}

	Vector3 Cross(const Vector3& v1, const Vector3& v2) {
		return { v1.y * v2.z - v1.z * v2.y, v1.z * v2.x - v1.x * v2.z, v1.x * v2.y - v1.y * v2.x };
	}

	Vector3 Project(const Vector3& v1, const Vector3& v2) {
		float len = Length(v2);
		if (len == 0.0f) {
			return { 0.0f,0.0f,0.0f };
		}

		return v2 * (Dot(v1, v2) / (len * len));
	}

	Vector3 Lerp(const Vector3& v1, const Vector3& v2, float t) {
		return { (1.0f - t) * v1.x + t * v2.x,(1.0f - t) * v1.y + t * v2.y,(1.0f - t) * v1.z + t * v2.z };
	}

	Vector3 Reflect(const Vector3& input, const Vector3& normal) {
		return input - 2.0f * (Dot(input, normal)) * normal;
	}

	float Distance(const Vector3& a, const Vector3& b) {
		float dx = a.x - b.x;
		float dy = a.y - b.y;
		float dz = a.z - b.z;
		return std::sqrt(dx * dx + dy * dy + dz * dz);
	}

	float DistanceSq(const Vector3& a, const Vector3& b) {
		float dx = a.x - b.x;
		float dy = a.y - b.y;
		float dz = a.z - b.z;
		return dx * dx + dy * dy + dz * dz;
	}

	Vector3 SmoothDamp(const Vector3& current, const Vector3& target, Vector3& currentVelocity, float smoothTime, float deltaTime) {
		smoothTime = std::max(smoothTime, 0.0001f);

		float omega = 2.0f / smoothTime;
		float x = omega * deltaTime;
		float exp = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);

		Vector3 change = current - target;
		Vector3 temp = (currentVelocity + change * omega) * deltaTime;

		currentVelocity = (currentVelocity - temp * omega) * exp;
		return target + (change + temp) * exp;
	}
}


} // namespace NemoEngine
