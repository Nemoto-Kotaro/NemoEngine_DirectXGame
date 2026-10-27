#pragma once

#include <array>
#include <NemoEngine/Graphics/Surface/Surface.h>

namespace NemoEngine {

class HalfLambertSurface final : public Surface {
public:
    static constexpr size_t kBlendModeCount = static_cast<size_t>(BlendMode::kCountOfBlendMode);

    HalfLambertSurface(PSOHandle opaqueUV, PSOHandle maskedUV, std::array<PSOHandle, kBlendModeCount> blendUV,
        PSOHandle opaqueNoUV, std::array<PSOHandle, kBlendModeCount> blendNoUV)
        : Surface("Half-Lambert", NemoEngine::GetDefaultAlphaMode(SurfaceUV::HalfLambert)), opaqueUV_(opaqueUV), maskedUV_(maskedUV),
          blendUV_(blendUV), opaqueNoUV_(opaqueNoUV), blendNoUV_(blendNoUV) {}

protected:
    std::optional<PSOHandle> FindPSO(VertexLayout layout, AlphaMode alpha, BlendMode blend) const override {
        if (layout == VertexLayout::PositionNormal) {
            if (alpha == AlphaMode::kOpaque) return opaqueNoUV_;
            if (alpha == AlphaMode::kBlend && static_cast<size_t>(blend) < blendNoUV_.size()) return blendNoUV_[static_cast<size_t>(blend)];
            return std::nullopt;
        }
        if (layout != VertexLayout::PositionUVNormal) return std::nullopt;
        if (alpha == AlphaMode::kOpaque) return opaqueUV_;
        if (alpha == AlphaMode::kMasked) return maskedUV_;
        if (alpha == AlphaMode::kBlend && static_cast<size_t>(blend) < blendUV_.size()) return blendUV_[static_cast<size_t>(blend)];
        return std::nullopt;
    }

private:
    PSOHandle opaqueUV_;
    PSOHandle maskedUV_;
    std::array<PSOHandle, kBlendModeCount> blendUV_;
    PSOHandle opaqueNoUV_;
    std::array<PSOHandle, kBlendModeCount> blendNoUV_;
};

class EnergyOrbSurface final : public Surface {
public:
    EnergyOrbSurface(PSOHandle core, PSOHandle glow)
        : Surface("Energy Orb", AlphaMode::kOpaque), core_(core), glow_(glow) {}

protected:
    std::optional<PSOHandle> FindPSO(VertexLayout layout, AlphaMode alpha, BlendMode blend) const override {
        if (layout != VertexLayout::PositionUVNormal || blend != BlendMode::kNormal) {
            return std::nullopt;
        }

        if (alpha == AlphaMode::kOpaque) {
            return core_;
        }

        if (alpha == AlphaMode::kBlend) {
            return glow_;
        }

        return std::nullopt;
    }

private:
    PSOHandle core_;
    PSOHandle glow_;
};

// Existing one-off appearances remain selectable without a new registry or PSO generator.
class SinglePSOSurface final : public Surface {
public:
    SinglePSOSurface(std::string_view name, VertexLayout layout, AlphaMode alpha, PSOHandle pso)
        : Surface(name, alpha), layout_(layout), pso_(pso) {}

protected:
    std::optional<PSOHandle> FindPSO(VertexLayout layout, AlphaMode alpha, BlendMode blend) const override {
        if (layout == layout_ && alpha == GetDefaultAlphaMode() && blend == BlendMode::kNormal) return pso_;
        return std::nullopt;
    }

private:
    VertexLayout layout_;
    PSOHandle pso_;
};

} // namespace NemoEngine
