#pragma once
#include <optional>
#include <string_view>
#include <NemoEngine/Graphics/Material/MaterialModes.h>
#include <NemoEngine/Graphics/Resources/VertexLayout.h>
#include <NemoEngine/Graphics/Surface/PSOHandle.h>
#include <NemoEngine/Graphics/Surface/SurfaceTypes.h>

namespace NemoEngine {

// A Surface describes a selectable 3D appearance, not one material instance.
class Surface {
public:
    Surface(std::string_view name, AlphaMode defaultAlphaMode)
        : name_(name), defaultAlphaMode_(defaultAlphaMode) {}
    virtual ~Surface() = default;

    std::string_view GetName() const { return name_; }
    AlphaMode GetDefaultAlphaMode() const { return defaultAlphaMode_; }

    bool Supports(VertexLayout layout) const;
    bool Supports(VertexLayout layout, AlphaMode mode) const;
    bool Supports(VertexLayout layout, BlendMode mode) const;
    PSOHandle ResolvePSO(VertexLayout layout, AlphaMode requestedAlpha, BlendMode requestedBlend) const;
    AlphaMode ResolveAlphaMode(VertexLayout layout, AlphaMode requestedAlpha) const;
    BlendMode ResolveBlendMode(VertexLayout layout, BlendMode requestedBlend) const;

protected:
    virtual std::optional<PSOHandle> FindPSO(VertexLayout layout, AlphaMode alpha, BlendMode blend) const = 0;

private:
    std::string_view name_;
    AlphaMode defaultAlphaMode_;
};

} // namespace NemoEngine
