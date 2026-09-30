#pragma once

#include <NemoEngine/Math/Math.h>
#include <cstdint>

namespace NemoEngine {

    enum class VertexLayout : uint32_t {
        PositionUVNormal,
        PositionNormal,
        LinePositionColor,
    };

    struct VertexData {
        Vector4 position = {};
        Vector2 texcoord = {};
        Vector3 normal = {};
    };

    struct VertexPositionNormal {
        Vector4 position = {};
        Vector3 normal = {};
    };

    struct LineVertex {
        Vector3 position = {};
        Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
    };

}
