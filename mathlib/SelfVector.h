#pragma once
namespace NemotoLibrary {

	struct Vector2 {
		float x;
		float y;
	};


	struct Vector3 {
		float x;
		float y;
		float z;

		Vector3(float vx = 0.0f, float vy = 0.0f, float vz = 0.0f) : x(vx), y(vy), z(vz) {};

		void operator+=(const Vector3& rhs);
		Vector3 operator+(const Vector3& rhs) const;

		void operator-=(const Vector3& rhs);
		Vector3 operator-(const Vector3& rhs) const;

		void operator*=(const float& num);
		Vector3 operator*(const float& num) const;

		void operator/=(const float& num);
		Vector3 operator/(const float& num) const;
	};

	float Dot(const Vector3& v1, const Vector3& v2);
	float Length(const Vector3& v);
	Vector3 Normalize(const Vector3& v);
	Vector3 Cross(const Vector3& v1, const Vector3& v2);

	struct Vector4 {
		float x;
		float y;
		float z;
		float w;
	};
}



