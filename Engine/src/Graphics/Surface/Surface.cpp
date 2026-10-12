#include <NemoEngine/Graphics/Surface/Surface.h>

#include <stdexcept>
#include <string>

namespace NemoEngine {

bool Surface::Supports(VertexLayout layout) const {
    return FindPSO(layout, defaultAlphaMode_, BlendMode::kNormal).has_value();
}

bool Surface::Supports(VertexLayout layout, AlphaMode mode) const {
    return FindPSO(layout, mode, BlendMode::kNormal).has_value();
}

bool Surface::Supports(VertexLayout layout, BlendMode mode) const {
    return mode != BlendMode::kCountOfBlendMode && FindPSO(layout, AlphaMode::kBlend, mode).has_value();
}

AlphaMode Surface::ResolveAlphaMode(VertexLayout layout, AlphaMode requestedAlpha) const {
    if (!Supports(layout)) {
        throw std::invalid_argument("Surface " + std::string(name_) + " does not support this vertex layout");
    }
    return Supports(layout, requestedAlpha) ? requestedAlpha : defaultAlphaMode_;
}

BlendMode Surface::ResolveBlendMode(VertexLayout layout, BlendMode requestedBlend) const {
    return Supports(layout, requestedBlend) ? requestedBlend : BlendMode::kNormal;
}

PSOHandle Surface::ResolvePSO(VertexLayout layout, AlphaMode requestedAlpha, BlendMode requestedBlend) const {
    const AlphaMode alpha = ResolveAlphaMode(layout, requestedAlpha);
    const BlendMode blend = alpha == AlphaMode::kBlend
        ? ResolveBlendMode(layout, requestedBlend) : BlendMode::kNormal;
    const auto pso = FindPSO(layout, alpha, blend);
    if (!pso || !pso->IsValid()) {
        throw std::logic_error("Surface " + std::string(name_) + " has no PSO for its default mode");
    }
    return *pso;
}

} // namespace NemoEngine
