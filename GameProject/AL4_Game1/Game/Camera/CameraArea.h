#pragma once
#include <NemoEngine/Math/Transform/Transform.h>
#include <array>

namespace NemoEngine { class Camera; }

struct CameraArea {
    enum Side { kLeft, kRight, kBottom, kTop, kSideCount };

    NemoEngine::Vector3 origin;
    NemoEngine::Vector3 center;
    std::array<NemoEngine::Vector3, kSideCount> normals;

    bool Update(const NemoEngine::Camera& camera, float planeZ);
    float GetDistance(Side side, const NemoEngine::Vector3& position, const NemoEngine::Vector3& halfSize = {}) const;
    NemoEngine::Vector3 ClampInside(const NemoEngine::Vector3& position, const NemoEngine::Vector3& halfSize) const;
};
