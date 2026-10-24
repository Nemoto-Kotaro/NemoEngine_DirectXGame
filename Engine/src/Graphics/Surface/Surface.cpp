#include <NemoEngine/Graphics/Surface/Surface.h>

#include <NemoEngine/Core/Logger/Logger.h>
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
        Logger::Log("Surface " + std::string(name_) + " does not support this vertex layout\n");
        return defaultAlphaMode_;
    }
    return Supports(layout, requestedAlpha) ? requestedAlpha : defaultAlphaMode_;
}

BlendMode Surface::ResolveBlendMode(VertexLayout layout, BlendMode requestedBlend) const {
    return Supports(layout, requestedBlend) ? requestedBlend : BlendMode::kNormal;
}

PSOHandle Surface::ResolvePSO(VertexLayout layout, AlphaMode requestedAlpha, BlendMode requestedBlend) const {
    if (!Supports(layout)) {
        Logger::Log("Surface " + std::string(name_) + " does not support this vertex layout\n");
        return {};
    }
    const AlphaMode alpha = ResolveAlphaMode(layout, requestedAlpha);
    const BlendMode blend = alpha == AlphaMode::kBlend
        ? ResolveBlendMode(layout, requestedBlend) : BlendMode::kNormal;
    const auto pso = FindPSO(layout, alpha, blend);
    if (!pso || !pso->IsValid()) {
        Logger::Log("Surface " + std::string(name_) + " has no PSO for its default mode\n");
        return {};
    }
    return *pso;
}

} // namespace NemoEngine
