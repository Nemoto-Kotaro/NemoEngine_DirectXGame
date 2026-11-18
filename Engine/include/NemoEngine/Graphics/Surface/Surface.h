#pragma once
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <NemoEngine/Graphics/Material/MaterialModes.h>
#include <NemoEngine/Graphics/Resources/VertexLayout.h>
#include <NemoEngine/Graphics/Surface/PSOHandle.h>

namespace NemoEngine {

class Surface {
public:
    struct Variant {
        VertexLayout layout;
        AlphaMode alpha;
        BlendMode blend;
        PSOHandle pso;
    };

    Surface(AlphaMode defaultAlphaMode, std::vector<Variant> variants)
        : defaultAlphaMode_(defaultAlphaMode), variants_(std::move(variants)) {}

    PSOHandle ResolvePSO(VertexLayout layout, std::optional<AlphaMode> requestedAlpha, BlendMode requestedBlend) const;

private:
    AlphaMode defaultAlphaMode_;
    std::vector<Variant> variants_;
};

} // namespace NemoEngine
