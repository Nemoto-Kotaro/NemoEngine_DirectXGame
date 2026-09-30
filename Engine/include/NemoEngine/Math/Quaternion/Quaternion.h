#pragma once
#include <NemoEngine/Math/Vector/Vector.h>

namespace NemoEngine {

struct Quaternion {
    float x;
    float y;
    float z;
    float w;


    Quaternion operator*(const Quaternion& quaternion) const;
    void operator*=(const Quaternion& quaternion);
};

namespace QuaternionMath {
    Quaternion Identity();
    Quaternion AxisAngle(Vector3 axis, float angle);
    Quaternion RotateX(float angle);
    Quaternion RotateY(float angle);
    Quaternion RotateZ(float angle);

    Quaternion Multiply(const Quaternion& a, const Quaternion& b);
    Vector3 RotateVector(const Quaternion& q, const Vector3& v);

    Quaternion Normalize(const Quaternion& q);
    float Length(const Quaternion& q);
    float LengthSq(const Quaternion& q);
    float Angle(const Quaternion& a, const Quaternion& b);
    Quaternion Conjugate(const Quaternion& q);
    Quaternion Inverse(const Quaternion& q);

    Quaternion LookRotation(const Vector3& forward, const Vector3& up);
    Quaternion Slerp(const Quaternion& a, const Quaternion& b, float t);
    Quaternion RotateTowards(const Quaternion& current, const Quaternion& target, float maxAngle);
    float Dot(const Quaternion& a, const Quaternion& b);

    Quaternion FromEuler(const Vector3& euler);
    Vector3 ToEuler(const Quaternion& q);
}

} // namespace NemoEngine