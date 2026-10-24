#include "BossMotion.h"
#include <algorithm>
#include <cmath>

using namespace NemoEngine;

float BossMotion::GetProgress(float motionTime, float motionTimer, EaseSelect easing) {
    if (motionTime <= 0.0f || motionTimer >= motionTime) return 1.0f;
    if (motionTimer <= 0.0f) return 0.0f;
    return Easing(easing.type, easing.mode).Evaluate(std::clamp(motionTimer / motionTime, 0.0f, 1.0f));
}

float BossMotion::Lerp(float start, float target, float motionTime, float motionTimer, EaseSelect easing) {
    return std::lerp(start, target, GetProgress(motionTime, motionTimer, easing));
}

Vector3 BossMotion::Lerp(const Vector3& start, const Vector3& target, float motionTime, float motionTimer, EaseSelect easing) {
    return Vector3Math::Lerp(start, target, GetProgress(motionTime, motionTimer, easing));
}

Quaternion BossMotion::Slerp(const Quaternion& start, const Quaternion& target, float motionTime, float motionTimer, EaseSelect easing) {
    return QuaternionMath::Slerp(start, target, GetProgress(motionTime, motionTimer, easing));
}

bool BossMotion::Homing(Vector3& position, Quaternion& heading, const Vector3& target, float speed, float turnSpeed, float arrivalRange, float deltaTime) {
    const Vector3 toTarget = target - position;
    const float distance = Vector3Math::Length(toTarget);
    if (distance <= (std::max)(arrivalRange, 0.0f)) {
        position = target;
        return true;
    }
    if (deltaTime <= 0.0f || speed <= 0.0f || turnSpeed <= 0.0f) return false;

    const Quaternion targetHeading = QuaternionMath::LookRotation(toTarget, {0.0f, 1.0f, 0.0f});
    heading = QuaternionMath::RotateTowards(heading, targetHeading, turnSpeed * deltaTime);
    // 近距離では旋回半径を小さくし、目標の周囲を回り続けるのを防ぐ。
    const float moveSpeed = (std::min)(speed, distance * turnSpeed * 0.5f);
    const float moveDistance = (std::min)(moveSpeed * deltaTime, distance);
    position += QuaternionMath::RotateVector(heading, {0.0f, 0.0f, 1.0f}) * moveDistance;
    if (Vector3Math::Distance(position, target) > (std::max)(arrivalRange, 0.0f)) return false;
    position = target;
    return true;
}
