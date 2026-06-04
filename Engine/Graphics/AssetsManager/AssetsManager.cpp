#include "AssetsManager.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Engine/Graphics/DirectXCommon/DirectXCommon.h"
#include <filesystem>
#include <fstream>
#include "Engine/Logger/Logger.h"



void AssetsManager::Initialize(GraphicsDevice* graphicsDevice, DirectXCommon* directXCommon) {
	textureManager_.Initialize(graphicsDevice, directXCommon);
	meshManager_.Initialize(graphicsDevice);
	graphicsDevice_ = graphicsDevice;
}


Model AssetsManager::LoadModel(const std::string& filePath) {
	Model model;
	ModelData modelData = LoadObjFile(filePath);
	model.meshHandle_ = meshManager_.CrateModelMesh(modelData.vertices, filePath);
	model.material_.color = modelData.material.color;
	model.texture_ = textureManager_.Load(modelData.material.textureFilePath);

	return model;
}





ModelData AssetsManager::LoadObjFile(const std::string& filePath) {
	ModelData modelData;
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
			//面情報から三角形をつくる(三角形限定)
			VertexData triangle[3];

			for (int32_t faceVertex = 0; faceVertex < 3; ++faceVertex) {
				std::string vertexDefinition;
				s >> vertexDefinition;
				//頂点への要素へのIndexは[位置,UV,法線]で格納、分解してIndexを取り出す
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
				triangle[faceVertex] = { position,texCoord,normal };
			}

			//左手系にするため逆に
			modelData.vertices.push_back(triangle[2]);
			modelData.vertices.push_back(triangle[1]);
			modelData.vertices.push_back(triangle[0]);
		} else if (identifier == "mtllib") {
			std::string materialFilename;
			s >> materialFilename;

			std::filesystem::path materialPath = path.parent_path() / materialFilename;

			//基本的にobjファイルと同一階層にmtlは存在させるのでディレクトリ名とファイル名を渡す
			modelData.material = LoadMaterialTemplateFile(materialPath.string());
		}
	}


	Logger::Log("ModelDataGet");
	return modelData;
}

MaterialLoadData AssetsManager::LoadMaterialTemplateFile(const std::string& filePath) {
	MaterialLoadData materialData;
	std::string line;
	std::filesystem::path path(filePath);
	Logger::Log(std::format("{}\n", filePath));
	std::ifstream file(filePath);
	assert(file.is_open());

	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream s(line);
		s >> identifier;

		//identifierに応じた処理
		if (identifier == "map_Kd") {
			std::string textureFilename;
			s >> textureFilename;
			//連結してファイルパスにする
			std::filesystem::path texturePath = path.parent_path() / textureFilename;

			materialData.textureFilePath = texturePath.string();
		} else if (identifier == "Kd") {
			s >> materialData.color.x
				>> materialData.color.y
				>> materialData.color.z;

			materialData.color.w = 1.0f;
		}
	}

	return materialData;
}