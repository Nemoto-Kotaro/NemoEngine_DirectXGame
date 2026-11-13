#pragma once

namespace NemoEngine {

	struct Vector2 {
		float x;
		float y;

		Vector2(float vx = 0.0f, float vy = 0.0f) : x(vx), y(vy) {};
	};

	Vector2 operator-(const Vector2& v);
	Vector2 operator+(const Vector2& lhs, const Vector2& rhs);
	Vector2 operator-(const Vector2& lhs, const Vector2& rhs);
	Vector2 operator*(const Vector2& lhs, const Vector2& rhs);

	Vector2 operator*(const Vector2& v, float num);
	Vector2 operator*(float num, const Vector2& v);

	Vector2 operator/(const Vector2& v, float num);

	Vector2& operator+=(Vector2& lhs, const Vector2& rhs);
	Vector2& operator-=(Vector2& lhs, const Vector2& rhs);

	Vector2& operator*=(Vector2& v, float num);
	Vector2& operator/=(Vector2& v, float num);

	namespace Vector2Math {
		float Distance(const Vector2& a, const Vector2& b);
		float DistanceSq(const Vector2& a, const Vector2& b);

	}// namespace Vector2Math

	struct Vector3 {
		float x;
		float y;
		float z;

		Vector3(float vx = 0.0f, float vy = 0.0f, float vz = 0.0f) : x(vx), y(vy), z(vz) {};
	};


	Vector3 operator-(const Vector3& v);
	Vector3 operator+(const Vector3& lhs, const Vector3& rhs);
	Vector3 operator-(const Vector3& lhs, const Vector3& rhs);
	Vector3 operator*(const Vector3& lhs, const Vector3& rhs);

	Vector3 operator*(const Vector3& v, float num);
	Vector3 operator*(float num, const Vector3& v);

	Vector3 operator/(const Vector3& v, float num);

	Vector3& operator+=(Vector3& lhs, const Vector3& rhs);
	Vector3& operator-=(Vector3& lhs, const Vector3& rhs);

	Vector3& operator*=(Vector3& v, float num);
	Vector3& operator/=(Vector3& v, float num);

	namespace Vector3Math {
		float Dot(const Vector3& v1, const Vector3& v2);
		float Length(const Vector3& v);
		float LengthSq(const Vector3& v);
		Vector3 Normalize(const Vector3& v);
		Vector3 NormalizeWithFallback(const Vector3& v, const Vector3& fallback);
		Vector3 Cross(const Vector3& v1, const Vector3& v2);
		Vector3 Project(const Vector3& v1, const Vector3& v2);
		Vector3 Lerp(const Vector3& v1, const Vector3& v2, float t);
		Vector3 Reflect(const Vector3& input, const Vector3& normal);
		float Distance(const Vector3& a, const Vector3& b);
		float DistanceSq(const Vector3& a, const Vector3& b);
		Vector3 SmoothDamp(const Vector3& current, const Vector3& target, Vector3& currentVelocity, float smoothTime, float deltaTime);
	}// namespace Vector3Math

	struct Vector4 {
		float x;
		float y;
		float z;
		float w;
	};

	namespace ColorMath {
		Vector3 RGBToHSV(const Vector3& rgb);
		Vector3 HSVToRGB(const Vector3& hsv);
		Vector3 LerpHSV(const Vector3& start, const Vector3& end, float ratio);
	}





} // namespace NemoEngine
