#include "Model.h"
#include <cassert>
#include <filesystem>
#include <fstream>

#include "Engine/Debug/DebugUtility/DebugUtility.h"
#include "Engine/EngineCore.h"
#include "Engine/Logger/Logger.h"



//==========プロトタイプ宣言==========

MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);
ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);





//==========モデルデータ作成==========

void  ModelResource::CreateModelResource(const std::string& directoryPath, const std::string& filename) {
	//---------モデルのリソースを作る---------

	modelData_ = LoadObjFile(directoryPath, filename);

	GraphicsDevice* graphicsDevice = OriginalEngine::GetGraphicsDevice();

	vertexResource_ = graphicsDevice->CreateBufferResource(sizeof(VertexData) * modelData_.vertices.size());

	assert(!modelData_.vertices.empty());

	//頂点バッファビューを作成
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();//リソースの先頭をアドレスから使う
	vertexBufferView_.SizeInBytes = UINT(sizeof(VertexData) * modelData_.vertices.size());//使用するリソースのサイズは頂点の数
	vertexBufferView_.StrideInBytes = sizeof(VertexData);//1頂点あたりのサイズ

	//Resourceにデータを1書きこむ
	//書きこむためのアドレスを取得
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));
	std::memcpy(vertexData_, modelData_.vertices.data(), sizeof(VertexData) * modelData_.vertices.size());



	//---------マテリアル用のリソースを作る---------
	materialResource_ = graphicsDevice->CreateBufferResource(sizeof(Material));
	//書きこむためのアドレス取得
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	//デフォルトは白
	materialData_->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
	materialData_->enableLighting = true;
	materialData_->uvTransform = MatrixMath::MakeIdentity4x4();
	Logger::Log("CreateModelResourceGet");
}

Model::Model(const std::string& directoryPath, const std::string& filename) {
	resource_.CreateModelResource(directoryPath, filename);
	texture_ = OriginalEngine::GetWhite1x1Texture();
}


//==========マテリアル更新==========

void Model::MaterialUpdate() {
	resource_.materialData_->color = color_;
	resource_.materialData_->uvTransform = Make2DAffineMatrix(uvTransform_);
}

//==========モデルデータを作成==========

//モデルデータ作成
ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename) {
	ModelData modelData;
	std::vector<Vector4> positions;//位置
	std::vector<Vector3> normals;//法線
	std::vector<Vector2> texcoords;//テクスチャ座標
	std::string line;//ファイルから読み込んだ1行を格納するもの
	std::ifstream file(directoryPath + "/" + filename);//ファイルを開く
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
			texcoords.push_back(texcoord);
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
				Vector2 texcoord = texcoords[elementIndices[1] - 1];
				Vector3 normal = normals[elementIndices[2] - 1];
				triangle[faceVertex] = { position,texcoord,normal };
			}

			//左手系にするため逆に
			modelData.vertices.push_back(triangle[2]);
			modelData.vertices.push_back(triangle[1]);
			modelData.vertices.push_back(triangle[0]);
		} else if (identifier == "mtllib") {
			std::string materialFilename;
			s >> materialFilename;
			//基本的にobjファイルと同一階層にmtlは存在させるのでディレクトリ名とファイル名を渡す
			modelData.material = LoadMaterialTemplateFile(directoryPath, materialFilename);
		}
	}


	Logger::Log("ModelDataGet");
	return modelData;
}



//==========モデルデータを作成==========

MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename) {
	MaterialData materialData;
	std::string line;
	std::ifstream file(directoryPath + "/" + filename);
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
			materialData.textureFilePath = directoryPath + "/" + textureFilename;
		}
	}

	return materialData;
}
