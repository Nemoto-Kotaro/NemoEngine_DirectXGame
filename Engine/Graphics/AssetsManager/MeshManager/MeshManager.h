#pragma once
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"
#include <unordered_map>
class GraphicsDevice;

enum class MeshType : uint32_t {
	Quad,
	Triangle,
	Line,
	Sphere,
	Tunnel
};


class MeshManager {
private:
	std::unordered_map<MeshType, MeshResource> meshes_;

	MeshResource CreateMesh(uint32_t vertexCount,uint32_t vertexIndexCount);

	void CreateSpriteMash(GraphicsDevice* graphicsDevice);
	void CreateQuadMash(GraphicsDevice* graphicsDevice);
	void CreateTriangle(GraphicsDevice* graphicsDevice);
	void CreateLine(GraphicsDevice* graphicsDevice);
	void CreateSphere(GraphicsDevice* graphicsDevice);
	void CreateTunnelMesh(GraphicsDevice* graphicsDevice);
	
	GraphicsDevice* graphicsDevice_;
public:
	void Initialize(GraphicsDevice* graphicsDevice);
	MeshResource* GetMeshResource(MeshType meshType) { return &meshes_.at(meshType); };
};

