#include <NemoEngine/Graphics/Surface/Surface.h>

namespace NemoEngine {

PSOHandle Surface::ResolvePSO(VertexLayout layout, std::optional<AlphaMode> requestedAlpha, BlendMode requestedBlend) const {
    const auto resolve = [&](AlphaMode alpha) {
        PSOHandle normal;
        for (const Variant& variant : variants_) {
            if (variant.layout != layout || variant.alpha != alpha) {
                continue;
            }

            if (alpha == AlphaMode::kBlend && variant.blend == requestedBlend) {
                return variant.pso;
            }

            if (variant.blend == BlendMode::kNormal) {
                normal = variant.pso;
            }
        }

        return normal;
    };

    if (requestedAlpha && *requestedAlpha != defaultAlphaMode_) {
        const PSOHandle pso = resolve(*requestedAlpha);
        if (pso.IsValid()) {
            return pso;
        }
    }

    return resolve(defaultAlphaMode_);
}

} // namespace NemoEngine
