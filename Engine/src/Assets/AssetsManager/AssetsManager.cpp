#include "AssetsManager.h"
#include "Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Graphics/Upload/UploadContext.h"
#include <filesystem>
#include <fstream>
#include <NemoEngine/Core/Logger/Logger.h>



namespace NemoEngine {

void AssetsManager::Initialize(GraphicsDevice* graphicsDevice, UploadContext* uploadContext) {
	textureManager_.Initialize(graphicsDevice, uploadContext);
	meshManager_.Initialize(graphicsDevice);
	graphicsDevice_ = graphicsDevice;
}

void AssetsManager::Finalize() {
	modelCache_.clear();
	textureManager_.Finalize();
	meshManager_.Finalize();
	graphicsDevice_ = nullptr;
}


Model AssetsManager::LoadModel(const std::string& filePath) {
	//既にキャッシュされているならそれを返す
	const auto found = modelCache_.find(filePath);
	if (found != modelCache_.end()) {
		return found->second;
	}

	Model model;
	std::vector<ModelData> modelDataList = LoadObjFile(filePath);
	for (size_t i = 0; i < modelDataList.size(); ++i) {
		const ModelData& modelData = modelDataList[i];
		if (modelData.vertices.empty() && modelData.positionNormalVertices.empty()) {
			continue;
		}

		SubMesh subMesh;
		if (modelData.vertexLayout == VertexLayout::PositionNormal) {
			subMesh.meshHandle = meshManager_.CreateModelMesh(modelData.positionNormalVertices, filePath + "#" + std::to_string(i));
		} else {
			subMesh.meshHandle = meshManager_.CreateModelMesh(modelData.vertices, filePath + "#" + std::to_string(i));
		}



		subMesh.texture = textureManager_.GetWhite1x1Texture();
		subMesh.material.color = modelData.material.color;
		subMesh.material.enableLighting = true;
		if (modelData.vertexLayout == VertexLayout::PositionUVNormal && !modelData.material.textureFilePath.empty()) {
			const Texture texture = textureManager_.Load(modelData.material.textureFilePath);
			if (texture.handle.ptr != 0) {
				subMesh.texture = texture;
			}
		}

		model.subMeshes_.push_back(subMesh);
	}

	//キャッシュ
	modelCache_.emplace(filePath, model);

	return model;
}

Model AssetsManager::CreatePrimitiveModel(PrimitiveType primitiveType) {
	Model model;
	SubMesh subMesh;
	subMesh.meshHandle = meshManager_.GetMeshHandle(primitiveType);
	subMesh.texture = textureManager_.GetWhite1x1Texture();
	// 従来のプリミティブ描画と同様、標準状態ではライティングを適用しない。
	subMesh.material.enableLighting = false;

	model.subMeshes_.push_back(subMesh);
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
	if (!file) {
		return {};
	}

	const auto readIndex = [](const std::string& token, size_t count, size_t& index) {
		index = 0;
		for (const char character : token) {
			if (character < '0' || character > '9') {
				return false;
			}

			const size_t digit = character - '0';
			if (digit > count || index > (count - digit) / 10) {
				return false;
			}

			index = index * 10 + digit;
		}

		return index > 0;
	};

	while (std::getline(file, line)) {
		std::string identifier; std::istringstream s(line);
		s >> identifier;//先頭の識別子を読む

		if (identifier == "v") {
			Vector4 position{};
			if (!(s >> position.x >> position.y >> position.z)) {
				return {};
			}

			position.w = 1.0f;
			position.x *= -1.0f;
			positions.push_back(position);
		} else if (identifier == "vt") {
			Vector2 texcoord;
			if (!(s >> texcoord.x >> texcoord.y)) {
				return {};
			}

			texcoord.y = 1.0f - texcoord.y;
			texCoords.push_back(texcoord);
		} else if (identifier == "vn") {
			Vector3 normal;
			if (!(s >> normal.x >> normal.y >> normal.z)) {
				return {};
			}

			normal.x *= -1.0f;
			normals.push_back(normal);
		} else if (identifier == "f") {
			std::vector<VertexData> faceVertices;
			std::vector<VertexPositionNormal> positionNormalFaceVertices;
			bool faceHasUV = false;
			bool firstVertex = true;
			std::string vertexDefinition;
			while (s >> vertexDefinition) {
				std::istringstream v(vertexDefinition);
				std::string positionIndex;
				std::string texcoordIndex;
				std::string normalIndex;
				std::getline(v, positionIndex, '/');
				std::getline(v, texcoordIndex, '/');
				std::getline(v, normalIndex, '/');
				const bool vertexHasUV = !texcoordIndex.empty();
				if (firstVertex) {
					faceHasUV = vertexHasUV;
					firstVertex = false;
				} else {
					if (faceHasUV != vertexHasUV) {
						return {};
					}
				}

				size_t pi{}, ni{}, ti{};
				if (!readIndex(positionIndex, positions.size(), pi) || !readIndex(normalIndex, normals.size(), ni)) {
					return {};
				}

				const Vector4 position = positions[pi - 1];
				const Vector3 normal = normals[ni - 1];
				if (faceHasUV) {
					if (!readIndex(texcoordIndex, texCoords.size(), ti)) {
						return {};
					}

					faceVertices.push_back({ position, texCoords[ti - 1], normal });
				} else {
					positionNormalFaceVertices.push_back({ position, normal });
				}
			}

			const VertexLayout faceLayout = faceHasUV ? VertexLayout::PositionUVNormal : VertexLayout::PositionNormal;
			const bool hasVertices = !currentModelData->vertices.empty() || !currentModelData->positionNormalVertices.empty();
			if (hasVertices) {
				if (currentModelData->vertexLayout != faceLayout) {
					return {};
				}
			} else {
				currentModelData->vertexLayout = faceLayout;
			}

			if (faceHasUV) {
				for (size_t i = 1; i + 1 < faceVertices.size(); ++i) {
					currentModelData->vertices.push_back(faceVertices[i + 1]);
					currentModelData->vertices.push_back(faceVertices[i]);
					currentModelData->vertices.push_back(faceVertices[0]);
				}
			} else {
				for (size_t i = 1; i + 1 < positionNormalFaceVertices.size(); ++i) {
					currentModelData->positionNormalVertices.push_back(positionNormalFaceVertices[i + 1]);
					currentModelData->positionNormalVertices.push_back(positionNormalFaceVertices[i]);
					currentModelData->positionNormalVertices.push_back(positionNormalFaceVertices[0]);
				}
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
			if (!currentModelData->vertices.empty() || !currentModelData->positionNormalVertices.empty()) {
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
	if (!file) {
		return {};
	}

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
