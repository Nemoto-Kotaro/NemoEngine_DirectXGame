#include <NemoEngine/Math/Vector/Vector.h>
#include <cmath>
#include <algorithm>


namespace NemoEngine {

Vector3 ColorMath::RGBToHSV(const Vector3& rgb) {
	const float maximum = (std::max)({ rgb.x, rgb.y, rgb.z });
	const float minimum = (std::min)({ rgb.x, rgb.y, rgb.z });
	const float chroma = maximum - minimum;
	if (chroma == 0.0f) {
		return { 0, 0, maximum };
	}

	float hue = 0.0f;
	if (maximum == rgb.x) {
		hue = (rgb.y - rgb.z) / chroma;
	} else if (maximum == rgb.y) {
		hue = 2.0f + (rgb.z - rgb.x) / chroma;
	} else {
		hue = 4.0f + (rgb.x - rgb.y) / chroma;
	}

	hue /= 6.0f;
	return { hue - std::floor(hue), chroma / maximum, maximum };
}

Vector3 ColorMath::HSVToRGB(const Vector3& hsv) {
	const float hue = 6.0f * (hsv.x - std::floor(hsv.x));
	const float chroma = hsv.z * hsv.y;
	const float middle = chroma * (1.0f - std::abs(std::fmod(hue, 2.0f) - 1.0f));
	const float base = hsv.z - chroma;
	Vector3 rgb;
	switch (static_cast<int>(hue)) {
	case 0: rgb = { chroma, middle, 0 }; break;
	case 1: rgb = { middle, chroma, 0 }; break;
	case 2: rgb = { 0, chroma, middle }; break;
	case 3: rgb = { 0, middle, chroma }; break;
	case 4: rgb = { middle, 0, chroma }; break;
	default: rgb = { chroma, 0, middle }; break;
	}

	return rgb + Vector3{ base, base, base };
}

Vector3 ColorMath::LerpHSV(const Vector3& start, const Vector3& end, float ratio) {
	Vector3 startHSV = RGBToHSV(start);
	Vector3 endHSV = RGBToHSV(end);
	if (startHSV.y == 0.0f) {
		startHSV.x = endHSV.x;
	}

	if (endHSV.y == 0.0f) {
		endHSV.x = startHSV.x;
	}

	float hueDifference = endHSV.x - startHSV.x;
	if (hueDifference > 0.5f) {
		hueDifference -= 1.0f;
	} else if (hueDifference < -0.5f) {
		hueDifference += 1.0f;
	}

	return HSVToRGB({ startHSV.x + hueDifference * ratio, std::lerp(startHSV.y, endHSV.y, ratio),
		std::lerp(startHSV.z, endHSV.z, ratio) });
}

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
