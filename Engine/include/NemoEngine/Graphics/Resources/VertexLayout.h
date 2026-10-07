#pragma once

#include <cstdint>

namespace NemoEngine {

//Vertexの構造,UVありなしとか
enum class VertexLayout : uint32_t {
    PositionUVNormal,
    PositionNormal,
    LinePositionColor,
};

} // namespace NemoEngine
