#pragma once

#include "Engine/Graphics/AssetsManager/TextureLoader/TextureLoader.h"
#include "Engine/Graphics/AssetsManager/MeshManager/MeshManager.h"
#include "Engine/Assets/Model/Model.h"
#include <unordered_map>

namespace NemoEngine {

class UploadContext;
class GraphicsDevice;


//モデルデータ
struct ModelData {
	std::vector<VertexData> vertices;
	std::vector<VertexPositionNormal> positionNormalVertices;
	VertexLayout vertexLayout = VertexLayout::PositionUVNormal;
	MaterialLoadData material = { "", { 1.0f, 1.0f, 1.0f, 1.0f } };
};


class AssetsManager {
private:
	TextureManager textureManager_;
	MeshManager meshManager_;
	GraphicsDevice* graphicsDevice_;

	std::unordered_map<std::string, MaterialLoadData> LoadMaterialTemplateFile(const std::string& filePath);
	std::vector<ModelData> LoadObjFile(const std::string& filePath);

public:
	TextureManager* GetTextureLoader() { return &textureManager_; };
	MeshManager* GetMeshManager() { return &meshManager_; };

	void Initialize(GraphicsDevice* graphicsDevice, UploadContext* uploadContext);
	void Finalize();
	Model LoadModel(const std::string& filePath);
	Model CreatePrimitiveModel(PrimitiveType primitiveType);

	Texture Load(const std::string& filePath);
};



} // namespace NemoEngine
