#pragma once

#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <NemoEngine/Math/Math.h>
#include <NemoEngine/Graphics/Surface/PSOHandle.h>

namespace NemoEngine {

struct MeshResource;

struct RenderItem {
	MeshResource* meshResource = nullptr;
	Material material;
	PSOHandle pso;
	Texture texture{};
	Matrix4x4 world{};
};

struct RenderLineItem {
	Vector3 start;
	Vector3 end;
	Vector4 color;
};

} // namespace NemoEngine
