#pragma once
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"
#include <unordered_map>
class GraphicsDevice;

enum class MeshType : uint32_t {
	Sprite,
	Quad,
	Triangle,
	Line,
	Sphere
};


class MeshManager {
private:
	std::unordered_map<MeshType, MeshResource> meshes_;

	const uint32_t kSphereSubdivision_ = 16;
	void CreateSpriteMash(GraphicsDevice* graphicsDevice);
	void CreateQuadMash(GraphicsDevice* graphicsDevice);
	void CreateTriangle(GraphicsDevice* graphicsDevice);
	void CreateLine(GraphicsDevice* graphicsDevice);
	void CreateSphere(GraphicsDevice* graphicsDevice);

public:
	void Initialize(GraphicsDevice* graphicsDevice);
	MeshResource* GetMeshResource(MeshType meshType) { return &meshes_.at(meshType); };
};

