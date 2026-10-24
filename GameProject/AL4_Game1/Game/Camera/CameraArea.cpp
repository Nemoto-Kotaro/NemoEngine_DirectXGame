#include "CameraArea.h"
#include <NemoEngine/Graphics/Camera/Camera.h>
#include <NemoEngine/Core/Logger/Logger.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

using namespace NemoEngine;

bool CameraArea::Update(const Camera& camera, float planeZ) {
    const Transform& transform = camera.GetTransform();
    const Vector2 resolution = camera.Get2DTargetScreenSize();
    if (resolution.x <= 0.0f || resolution.y <= 0.0f || transform.translate.z >= planeZ) return false;
    const float tanY = std::tan(camera.GetFovY() * 0.5f);
    const float tanX = tanY * resolution.x / resolution.y;
    const float diagonalHalfFov = std::atan(std::hypot(tanX, tanY));
    const float safetyAngle = 5.0f * std::numbers::pi_v<float> / 180.0f;
    const float maxTilt = (std::min)(std::numbers::pi_v<float> * 0.25f, std::numbers::pi_v<float> * 0.5f - diagonalHalfFov - safetyAngle);
    const Vector3 forward = QuaternionMath::RotateVector(transform.rotation, {0.0f, 0.0f, 1.0f});
    if (maxTilt <= 0.0f || forward.z < std::cos(maxTilt)) return false;

    origin = transform.translate;
    center = origin + forward * ((planeZ - origin.z) / forward.z);
    const std::array<Vector3, kSideCount> localNormals = {Vector3{1.0f, 0.0f, tanX}, Vector3{-1.0f, 0.0f, tanX}, Vector3{0.0f, 1.0f, tanY}, Vector3{0.0f, -1.0f, tanY}};
    for (size_t i = 0; i < normals.size(); ++i) normals[i] = Vector3Math::Normalize(QuaternionMath::RotateVector(transform.rotation, localNormals[i]));
    return true;
}

float CameraArea::GetDistance(Side side, const Vector3& position, const Vector3& halfSize) const {
    const Vector3& normal = normals[side];
    const float radius = std::abs(normal.x) * halfSize.x + std::abs(normal.y) * halfSize.y + std::abs(normal.z) * halfSize.z;
    return Vector3Math::Dot(position - origin, normal) - radius;
}

Vector3 CameraArea::ClampInside(const Vector3& position, const Vector3& halfSize) const {
    bool isInside = true;
    for (int i = 0; i < kSideCount; ++i) {
        if (GetDistance(static_cast<Side>(i), position, halfSize) < 0.0f) isInside = false;
    }
    if (isInside) return position;

    Vector3 nearest = center;
    nearest.z = position.z;
    float nearestDistance = (std::numeric_limits<float>::max)();
    auto consider = [&](const Vector3& candidate) {
        for (int i = 0; i < kSideCount; ++i) {
            if (GetDistance(static_cast<Side>(i), candidate, halfSize) < -0.0001f) return;
        }
        const float distance = Vector3Math::DistanceSq(position, candidate);
        if (distance < nearestDistance) {
            nearest = candidate;
            nearestDistance = distance;
        }
    };

    // 押し戻し先の候補は各辺の最近点と、辺どうしの交点。
    for (int i = 0; i < kSideCount; ++i) {
        Vector3 normal = normals[i];
        normal.z = 0.0f;
        const float distance = GetDistance(static_cast<Side>(i), position, halfSize);
        consider(position - normal * (distance / Vector3Math::LengthSq(normal)));
        for (int j = i + 1; j < kSideCount; ++j) {
            const Vector3& other = normals[j];
            const float determinant = normal.x * other.y - normal.y * other.x;
            if (std::abs(determinant) < 0.000001f) continue;
            const float otherDistance = GetDistance(static_cast<Side>(j), position, halfSize);
            const Vector3 correction{(normal.y * otherDistance - other.y * distance) / determinant, (other.x * distance - normal.x * otherDistance) / determinant, 0.0f};
            consider(position + correction);
        }
    }
    if (nearestDistance == (std::numeric_limits<float>::max)()) Logger::Log("CameraArea: object is too large for the visible area.\n");
    return nearest;
}
