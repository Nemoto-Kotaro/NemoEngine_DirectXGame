#pragma once
#include <NemoEngine/Core/Utility/Easing/Easing.h>
#include <NemoEngine/Math/Quaternion/Quaternion.h>
#include <NemoEngine/Math/Transform/Transform.h>
#include <span>

namespace NemoEngine { class Camera; }

class BossMotion {
public:
    static float GetProgress(float motionTime, float motionTimer, EaseSelect easing = {});
    // 周期は秒、位相はPI単位。
    static float Wave(float amplitude, float periodTime, float elapsedTimer, float phase = 0.0f);
    static float Lerp(float start, float target, float motionTime, float motionTimer, EaseSelect easing = {});
    static NemoEngine::Vector3 Lerp(const NemoEngine::Vector3& start, const NemoEngine::Vector3& target, float motionTime, float motionTimer, EaseSelect easing = {});
    static NemoEngine::Quaternion Slerp(const NemoEngine::Quaternion& start, const NemoEngine::Quaternion& target, float motionTime, float motionTimer, EaseSelect easing = {});
    // 角度はPI単位（1で半回転）。
    static NemoEngine::Quaternion RotateZ(const NemoEngine::Quaternion& baseRotation, float startAngle, float targetAngle, float motionTime, float motionTimer, EaseSelect easing = {});
    static void Shake(NemoEngine::Camera* camera, float time, const NemoEngine::Vector3& amplitude, float frequency);
    static NemoEngine::Vector3 GetFarthestBoxPoint(std::span<const NemoEngine::Transform> boxes, const NemoEngine::Vector3& scale);
    static void Chase(NemoEngine::Vector3& position, float& currentSpeed, const NemoEngine::Vector3& target, float speed, float acceleration, float arrivalRange, float deltaTime);
    static bool Homing(NemoEngine::Vector3& position, NemoEngine::Quaternion& heading, const NemoEngine::Vector3& target, float speed, float turnSpeed, float arrivalRange, float deltaTime);
};
