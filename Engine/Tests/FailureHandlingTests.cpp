#include <NemoEngine/Assets/Sprite/Sprite.h>
#include <NemoEngine/Core/Logger/Logger.h>
#include "Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Graphics/Surface/BuiltinSurfaces.h"
#include <cassert>
#include <limits>

// GPUを起動せず、失敗時の戻り値と状態保持だけを確認する。
namespace NemoEngine {
void Logger::Log(const std::string&) {}
Texture TextureLoad(const std::string&) { assert(false); return {}; }
void DrawSprite(Sprite&, const Transform2D&) { assert(false); }
Matrix4x4 Make2DAffineMatrix(const Transform2D&) { assert(false); return {}; }
}

int main() {
    using namespace NemoEngine;
    DescriptorAllocator descriptors;
    assert(descriptors.Allocate() == DescriptorAllocator::kInvalidIndex);
    assert(descriptors.currentIndex == 0);

    SinglePSOSurface surface("Test", VertexLayout::PositionUVNormal, AlphaMode::kOpaque, PSOHandle{0});
    assert(surface.ResolvePSO(VertexLayout::PositionUVNormal, AlphaMode::kOpaque, BlendMode::kNormal).IsValid());
    assert(!surface.ResolvePSO(VertexLayout::PositionNormal, AlphaMode::kOpaque, BlendMode::kNormal).IsValid());
    SinglePSOSurface missing("Missing", VertexLayout::PositionUVNormal, AlphaMode::kOpaque, PSOHandle{});
    assert(!missing.ResolvePSO(VertexLayout::PositionUVNormal, AlphaMode::kOpaque, BlendMode::kNormal).IsValid());

    Sprite sprite;
    sprite.SetTexture({});
    sprite.SetTextureRect({0, 0}, {1, 1});
    assert(!sprite.HasVisual() && !sprite.GetTextureRect());
    sprite.SetTexture(Texture{{1}, {32, 32, 1}});
    sprite.SetTextureRect({4, 4}, {8, 8});
    sprite.SetTexture({});
    sprite.SetTextureRect({31, 0}, {8, 8});
    sprite.SetTextureRect({0, 0}, {std::numeric_limits<float>::quiet_NaN(), 8});
    assert(sprite.GetTextureMetadata()->width == 32);
    assert(sprite.GetTextureRect()->topLeft.x == 4 && sprite.GetTextureRect()->size.x == 8);
}
