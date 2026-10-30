#pragma once

#include <array>
#include <NemoEngine/Graphics/Material/MaterialModes.h>

namespace NemoEngine {

// UVを持つ3Dメッシュで選べるSurface。
enum class SurfaceUV {
    HalfLambert,
    Lambert,
    Unlit,
    EnergyOrb,
};

// UVを持たない3Dメッシュで選べるSurface。
enum class SurfaceNoUV {
    HalfLambert,
};

inline constexpr std::array kSurfaceUVChoices = {
    SurfaceUV::HalfLambert,
    SurfaceUV::Lambert,
    SurfaceUV::Unlit,
    SurfaceUV::EnergyOrb,
};

inline constexpr std::array kSurfaceNoUVChoices = {
    SurfaceNoUV::HalfLambert,
};

constexpr AlphaMode GetDefaultAlphaMode(SurfaceUV surface) {
    switch (surface) {
    case SurfaceUV::Lambert:
    case SurfaceUV::Unlit:
        return AlphaMode::kMasked;
    default:
        return AlphaMode::kOpaque;
    }
}

constexpr AlphaMode GetDefaultAlphaMode(SurfaceNoUV) {
    return AlphaMode::kOpaque;
}

} // namespace NemoEngine
