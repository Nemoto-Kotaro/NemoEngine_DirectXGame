#pragma once
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"
#include "Engine/Assets/AssetsHandle/AssetsHandle.h"
#include <unordered_map>
#include <string>
namespace NemoEngine {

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
	std::unordered_map<std::string, MeshResource> modelMeshCache_;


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
	MeshHandle CreateModelMesh(std::vector<VertexData> vertices, const std::string& key);

	MeshResource* GetModelMesh(const std::string& key) { return &modelMeshCache_.at(key); };
	MeshResource* GetMeshResource(MeshType meshType) { return &meshes_.at(meshType); };
};



} // namespace NemoEngine