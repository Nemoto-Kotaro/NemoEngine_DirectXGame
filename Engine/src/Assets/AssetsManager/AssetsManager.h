#pragma once

#include "Assets/AssetsManager/TextureLoader/TextureLoader.h"
#include "Assets/AssetsManager/MeshManager/MeshManager.h"
#include <NemoEngine/Assets/Model/Model.h>
#include <unordered_map>

namespace NemoEngine {

class UploadContext;
class GraphicsDevice;

// OBJ/MTLの読み込み中だけ使用する中間データ
struct MaterialLoadData {
	std::string textureFilePath;
	Vector4 color;
};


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

	std::unordered_map<std::string, Model> modelCache_;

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
