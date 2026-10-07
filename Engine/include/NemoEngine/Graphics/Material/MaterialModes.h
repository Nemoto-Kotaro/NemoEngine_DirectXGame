#pragma once

namespace NemoEngine {

enum class AlphaMode {
    kOpaque,
    kMasked,
    kBlend,
};

enum class BlendMode {
    kNormal,
    kAdd,
    kSubtract,
    kMultiply,
    kScreen,
    kCountOfBlendMode,
};

} // namespace NemoEngine
