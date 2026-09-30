#pragma once
#include <NemoEngine/Graphics/GraphicsComponent/GraphicsComponent.h>
#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <unordered_map>
#include <string>
namespace NemoEngine {

class GraphicsDevice;

class MeshManager {
private:
	std::unordered_map<PrimitiveType, MeshResource> meshes_;
	std::unordered_map<std::string, MeshResource> modelMeshCache_;


	MeshResource CreateMesh(uint32_t vertexCount,uint32_t vertexIndexCount);

	void CreateSpriteMash(GraphicsDevice* graphicsDevice);
	void CreateQuadMash(GraphicsDevice* graphicsDevice);
	void CreateTriangle(GraphicsDevice* graphicsDevice);
	void CreateSphere(GraphicsDevice* graphicsDevice);
	void CreateCube(GraphicsDevice* graphicsDevice);
	void CreateCylinder(GraphicsDevice* graphicsDevice);
	void CreateTunnelMesh(GraphicsDevice* graphicsDevice);
	
	GraphicsDevice* graphicsDevice_;
public:
	void Initialize(GraphicsDevice* graphicsDevice);
	void Finalize();
	MeshHandle CreateModelMesh(std::vector<VertexData> vertices, const std::string& key);
	MeshHandle CreateModelMesh(std::vector<VertexPositionNormal> vertices, const std::string& key);

	MeshResource* GetModelMesh(const std::string& key) { return &modelMeshCache_.at(key); };
	MeshHandle GetMeshHandle(PrimitiveType primitiveType);
};



} // namespace NemoEngine
