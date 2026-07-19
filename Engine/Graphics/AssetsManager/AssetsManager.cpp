#include "AssetsManager.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Engine/Graphics/DirectXCommon/DirectXCommon.h"
#include <filesystem>
#include <fstream>
#include "Engine/Logger/Logger.h"



namespace NemoEngine {

void AssetsManager::Initialize(GraphicsDevice* graphicsDevice, DirectXCommon* directXCommon) {
	textureManager_.Initialize(graphicsDevice, directXCommon);
	meshManager_.Initialize(graphicsDevice);
	graphicsDevice_ = graphicsDevice;
}


Model AssetsManager::LoadModel(const std::string& filePath) {
	Model model;
	std::vector<ModelData> modelDataList = LoadObjFile(filePath);
	for (size_t i = 0; i < modelDataList.size(); ++i) {
		const ModelData& modelData = modelDataList[i];
		if (modelData.vertices.empty()) {
			continue;
		}

		SubMesh subMesh;
		subMesh.meshHandle = meshManager_.CreateModelMesh(modelData.vertices, filePath + "#" + std::to_string(i));
		subMesh.texture = textureManager_.GetWhite1x1Texture();
		subMesh.material.color = modelData.material.color;
		subMesh.material.enableLighting = true;
		if (!modelData.material.textureFilePath.empty()) {
			subMesh.texture = textureManager_.Load(modelData.material.textureFilePath);
		}
		model.subMeshes_.push_back(subMesh);
	}

	return model;
}





std::vector<ModelData> AssetsManager::LoadObjFile(const std::string& filePath) {
	std::vector<ModelData> modelDataList(1);
	ModelData* currentModelData = &modelDataList.back();
	std::unordered_map<std::string, MaterialLoadData> materials;
	std::vector<Vector4> positions;//位置
	std::vector<Vector3> normals;//法線
	std::vector<Vector2> texCoords;//テクスチャ座標
	std::string line;//ファイルから読み込んだ1行を格納するもの
	std::filesystem::path path(filePath);

	std::ifstream file(filePath);//ファイルを開く
	Logger::Log(std::format("{}\n", filePath));
	assert(file.is_open());//開かなかったら止める

	while (std::getline(file, line)) {
		std::string identifier; std::istringstream s(line);
		s >> identifier;//先頭の識別子を読む

		if (identifier == "v") {
			Vector4 position;
			s >> position.x >> position.y >> position.z;
			position.w = 1.0f;
			position.x *= -1.0f;
			positions.push_back(position);
		} else if (identifier == "vt") {
			Vector2 texcoord;
			s >> texcoord.x >> texcoord.y;
			texcoord.y = 1.0f - texcoord.y;
			texCoords.push_back(texcoord);
		} else if (identifier == "vn") {
			Vector3 normal;
			s >> normal.x >> normal.y >> normal.z;
			normal.x *= -1.0f;
			normals.push_back(normal);
		} else if (identifier == "f") {
			std::vector<VertexData> faceVertices;
			std::string vertexDefinition;
			while (s >> vertexDefinition) {
				std::istringstream v(vertexDefinition);
				uint32_t elementIndices[3];
				for (int32_t element = 0; element < 3; ++element) {
					std::string index;
					std::getline(v, index, '/');
					elementIndices[element] = std::stoi(index);
				}

				Vector4 position = positions[elementIndices[0] - 1];
				Vector2 texCoord = texCoords[elementIndices[1] - 1];
				Vector3 normal = normals[elementIndices[2] - 1];
				faceVertices.push_back({ position, texCoord, normal });
			}

			for (size_t i = 1; i + 1 < faceVertices.size(); ++i) {
				currentModelData->vertices.push_back(faceVertices[i + 1]);
				currentModelData->vertices.push_back(faceVertices[i]);
				currentModelData->vertices.push_back(faceVertices[0]);
			}
		} else if (identifier == "mtllib") {
			std::string materialFilename;
			s >> materialFilename;

			std::filesystem::path materialPath = path.parent_path() / materialFilename;

			//基本的にobjファイルと同一階層にmtlは存在させるのでディレクトリ名とファイル名を渡す
			materials = LoadMaterialTemplateFile(materialPath.string());
		} else if (identifier == "o" || identifier == "g" || identifier == "usemtl") {
			std::string name;
			s >> name;
			if (!currentModelData->vertices.empty()) {
				MaterialLoadData activeMaterial = currentModelData->material;
				modelDataList.emplace_back();
				currentModelData = &modelDataList.back();
				currentModelData->material = activeMaterial;
			}
			if (identifier == "usemtl") {
				auto materialIt = materials.find(name);
				if (materialIt != materials.end()) {
					currentModelData->material = materialIt->second;
				}
			}
		}
	}


	Logger::Log("ModelDataGet");
	return modelDataList;
}

std::unordered_map<std::string, MaterialLoadData> AssetsManager::LoadMaterialTemplateFile(const std::string& filePath) {
	std::unordered_map<std::string, MaterialLoadData> materials;
	MaterialLoadData* materialData = nullptr;
	std::string line;
	std::filesystem::path path(filePath);
	Logger::Log(std::format("{}\n", filePath));
	std::ifstream file(filePath);
	assert(file.is_open());
	bool hasTexture = false;
	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream s(line);
		s >> identifier;

		if (identifier == "newmtl") {
			std::string materialName;
			s >> materialName;
			materialData = &materials[materialName];
			materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
		} else if (identifier == "map_Kd" && materialData != nullptr) {
			std::string textureFilename;
			s >> textureFilename;
			//連結してファイルパスにする
			std::filesystem::path texturePath = path.parent_path() / textureFilename;

			materialData->textureFilePath = texturePath.string();
			hasTexture = true;
		} else if (identifier == "Kd" && materialData != nullptr) {
			s >> materialData->color.x
				>> materialData->color.y
				>> materialData->color.z;

			materialData->color.w = 1.0f;
		}
	}

	if (hasTexture) {
		for (auto& [name, data] : materials) {
			if (!data.textureFilePath.empty()) {
				data.color = { 1.0f,1.0f,1.0f,1.0f };
			}
		}
	}

	return materials;
}

} // namespace NemoEngine
