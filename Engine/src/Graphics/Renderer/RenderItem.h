#pragma once

#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <NemoEngine/Assets/Model/Model.h>
#include <NemoEngine/Math/Math.h>
#include <NemoEngine/Graphics/Surface/PSOHandle.h>
#include <optional>
#include <vector>

namespace NemoEngine {

struct MeshResource;

struct RenderItem {
	MeshResource* meshResource = nullptr;
	Material material;
	PSOHandle pso;
	Texture texture{};
	Matrix4x4 world{};
	std::optional<Matrix4x4> uvTransformOverride;
};

struct RenderLineItem {
	Vector3 start;
	Vector3 end;
	Vector4 color;
};

struct ParticleRenderInstance {
	Transform transform;
	Vector4 color;
};

struct RenderParticleItem {
	Model model;
	BlendMode blendMode = BlendMode::kAdd;
	bool billboard = false;
	bool isFacingCenter = false;
	Vector3 emitterPosition{};
	std::optional<Vector3> billboardOrigin;
	std::vector<ParticleRenderInstance> instances;
};

} // namespace NemoEngine
