#include <NemoEngine/Graphics/Surface/Surface.h>
#include <NemoEngine/Graphics/Material/Material.h>
#include <cassert>

int main() {
    using namespace NemoEngine;
    Material material;
    assert(material.GetSurfaceId() == "half_lambert");
    material.alphaMode = AlphaMode::kBlend;
    material.SetSurface("example");
    assert(material.GetSurfaceId() == "example");
    assert(!material.alphaMode);

    const PSOHandle opaque{ 0 };
    const PSOHandle normal{ 1 };
    const PSOHandle add{ 2 };
    const auto layout = VertexLayout::PositionUVNormal;
    const PSOHandle masked{ 3 };
    const Surface isSurfaceOnly(AlphaMode::kMasked, {
        { layout, AlphaMode::kOpaque, BlendMode::kNormal, opaque },
        { layout, AlphaMode::kMasked, BlendMode::kNormal, masked },
        { layout, AlphaMode::kBlend, BlendMode::kNormal, normal },
        { layout, AlphaMode::kBlend, BlendMode::kAdd, add }
    });
    assert(isSurfaceOnly.ResolvePSO(layout, material.alphaMode, material.blendMode) == masked);
    assert(isSurfaceOnly.ResolvePSO(layout, AlphaMode::kOpaque, BlendMode::kNormal) == opaque);
    assert(isSurfaceOnly.ResolvePSO(layout, AlphaMode::kBlend, BlendMode::kAdd) == add);
    assert(isSurfaceOnly.ResolvePSO(layout, AlphaMode::kBlend, BlendMode::kMultiply) == normal);
    assert(!isSurfaceOnly.ResolvePSO(VertexLayout::PositionNormal, AlphaMode::kOpaque, BlendMode::kNormal).IsValid());
}
