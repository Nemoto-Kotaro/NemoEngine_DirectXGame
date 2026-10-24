#pragma once
#include <NemoEngine/Core/Utility/Easing/Easing.h>
#include <NemoEngine/Math/Quaternion/Quaternion.h>

class BossMotion {
public:
    static float GetProgress(float motionTime, float motionTimer, EaseSelect easing = {});
    static float Lerp(float start, float target, float motionTime, float motionTimer, EaseSelect easing = {});
    static NemoEngine::Vector3 Lerp(const NemoEngine::Vector3& start, const NemoEngine::Vector3& target, float motionTime, float motionTimer, EaseSelect easing = {});
    static NemoEngine::Quaternion Slerp(const NemoEngine::Quaternion& start, const NemoEngine::Quaternion& target, float motionTime, float motionTimer, EaseSelect easing = {});
    static bool Homing(NemoEngine::Vector3& position, NemoEngine::Quaternion& heading, const NemoEngine::Vector3& target, float speed, float turnSpeed, float arrivalRange, float deltaTime);
};
