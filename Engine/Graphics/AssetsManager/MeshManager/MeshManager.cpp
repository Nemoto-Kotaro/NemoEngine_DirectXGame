#include "MeshManager.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include <numbers>

void MeshManager::Initialize(GraphicsDevice* graphicsDevice) {
	CreateSpriteMash(graphicsDevice);
	CreateQuadMash(graphicsDevice);
	CreateTriangle(graphicsDevice);
	CreateLine(graphicsDevice);
	CreateSphere(graphicsDevice);
}

void MeshManager::CreateSpriteMash(GraphicsDevice* graphicsDevice) {
	MeshResource spriteMesh;

	//---------スプライト用の頂点リソース---------
	spriteMesh.vertexResource_ = graphicsDevice->CreateBufferResource(sizeof(VertexData) * 4);

	spriteMesh.vertexBufferView_.BufferLocation = spriteMesh.vertexResource_->GetGPUVirtualAddress();
	spriteMesh.vertexBufferView_.SizeInBytes = sizeof(VertexData) * 4;
	spriteMesh.vertexBufferView_.StrideInBytes = sizeof(VertexData);

	spriteMesh.vertexData_ = nullptr;
	spriteMesh.vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&spriteMesh.vertexData_));
	//Spriteを形作る。
	spriteMesh.vertexData_[0].position = { -0.5f,  0.5f, 0.0f, 1.0f };
	spriteMesh.vertexData_[0].texcoord = { 0.0f,1.0f };
	spriteMesh.vertexData_[0].normal = { 0.0f,0.0f,-1.0f };
	spriteMesh.vertexData_[1].position = { -0.5f, -0.5f, 0.0f, 1.0f };
	spriteMesh.vertexData_[1].texcoord = { 0.0f,0.0f };
	spriteMesh.vertexData_[1].normal = { 0.0f,0.0f,-1.0f };
	spriteMesh.vertexData_[2].position = { 0.5f,  0.5f, 0.0f, 1.0f };
	spriteMesh.vertexData_[2].texcoord = { 1.0f,1.0f };
	spriteMesh.vertexData_[2].normal = { 0.0f,0.0f,-1.0f };
	spriteMesh.vertexData_[3].position = { 0.5f, -0.5f, 0.0f, 1.0f };
	spriteMesh.vertexData_[3].texcoord = { 1.0f,0.0f };
	spriteMesh.vertexData_[3].normal = { 0.0f,0.0f,-1.0f };

	//---------indexリソース---------
	spriteMesh.indexResource_ = graphicsDevice->CreateBufferResource(sizeof(uint32_t) * 6);

	spriteMesh.indexBufferView_.BufferLocation = spriteMesh.indexResource_->GetGPUVirtualAddress();//リソースの先頭アドレスから使う
	spriteMesh.indexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;//index6つ分のサイズ
	spriteMesh.indexBufferView_.Format = DXGI_FORMAT_R32_UINT;//indexはuint32_tとする

	spriteMesh.indexData_ = nullptr;
	spriteMesh.indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&spriteMesh.indexData_));
	spriteMesh.indexData_[0] = 0; spriteMesh.indexData_[1] = 1; spriteMesh.indexData_[2] = 2;
	spriteMesh.indexData_[3] = 1; spriteMesh.indexData_[4] = 3; spriteMesh.indexData_[5] = 2;

	spriteMesh.indexCount = 6;

	meshes_[MeshType::Sprite] = spriteMesh;
}


void MeshManager::CreateQuadMash(GraphicsDevice* graphicsDevice) {
	MeshResource quadMesh;

	//---------スプライト用の頂点リソース---------
	quadMesh.vertexResource_ = graphicsDevice->CreateBufferResource(sizeof(VertexData) * 4);

	quadMesh.vertexBufferView_.BufferLocation = quadMesh.vertexResource_->GetGPUVirtualAddress();
	quadMesh.vertexBufferView_.SizeInBytes = sizeof(VertexData) * 4;
	quadMesh.vertexBufferView_.StrideInBytes = sizeof(VertexData);

	quadMesh.vertexData_ = nullptr;
	quadMesh.vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&quadMesh.vertexData_));
	//Spriteを形作る。
	quadMesh.vertexData_[0].position = { -0.5f,  0.5f, 0.0f, 1.0f };
	quadMesh.vertexData_[0].texcoord = { 0.0f,1.0f };
	quadMesh.vertexData_[0].normal = { 0.0f,0.0f,-1.0f };
	quadMesh.vertexData_[1].position = { -0.5f, -0.5f, 0.0f, 1.0f };
	quadMesh.vertexData_[1].texcoord = { 0.0f,0.0f };
	quadMesh.vertexData_[1].normal = { 0.0f,0.0f,-1.0f };
	quadMesh.vertexData_[2].position = { 0.5f,  0.5f, 0.0f, 1.0f };
	quadMesh.vertexData_[2].texcoord = { 1.0f,1.0f };
	quadMesh.vertexData_[2].normal = { 0.0f,0.0f,-1.0f };
	quadMesh.vertexData_[3].position = { 0.5f, -0.5f, 0.0f, 1.0f };
	quadMesh.vertexData_[3].texcoord = { 1.0f,0.0f };
	quadMesh.vertexData_[3].normal = { 0.0f,0.0f,-1.0f };

	//---------indexリソース---------
	quadMesh.indexResource_ = graphicsDevice->CreateBufferResource(sizeof(uint32_t) * 6);

	quadMesh.indexBufferView_.BufferLocation = quadMesh.indexResource_->GetGPUVirtualAddress();//リソースの先頭アドレスから使う
	quadMesh.indexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;//index6つ分のサイズ
	quadMesh.indexBufferView_.Format = DXGI_FORMAT_R32_UINT;//indexはuint32_tとする

	quadMesh.indexData_ = nullptr;
	quadMesh.indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&quadMesh.indexData_));
	quadMesh.indexData_[0] = 0; quadMesh.indexData_[1] = 2; quadMesh.indexData_[2] = 1;
	quadMesh.indexData_[3] = 1; quadMesh.indexData_[4] = 2; quadMesh.indexData_[5] = 3;
	
	quadMesh.indexCount = 6;

	meshes_[MeshType::Quad] = quadMesh;
}



void MeshManager::CreateTriangle(GraphicsDevice* graphicsDevice) {
	MeshResource triangleMesh;

	//---三角形のリソースを作る---
	triangleMesh.vertexResource_ = graphicsDevice->CreateBufferResource( sizeof(VertexData) * 3);

	triangleMesh.vertexBufferView_.BufferLocation = triangleMesh.vertexResource_->GetGPUVirtualAddress();
	triangleMesh.vertexBufferView_.SizeInBytes = sizeof(VertexData) * 3;
	triangleMesh.vertexBufferView_.StrideInBytes = sizeof(VertexData);

	triangleMesh.vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&triangleMesh.vertexData_));
	
	//板なのでnormalは{0.0f,0.0f,-1.0f}
	triangleMesh.vertexData_[0].position = { -0.5f,-0.5f,0.0f,1.0f };
	triangleMesh.vertexData_[0].texcoord = { 0.0f,1.0f };
	triangleMesh.vertexData_[0].normal = { 0.0f,0.0f,-1.0f };
	triangleMesh.vertexData_[1].position = { 0.0f,0.5f,0.0f,1.0f };
	triangleMesh.vertexData_[1].texcoord = { 0.5f,0.0f };
	triangleMesh.vertexData_[1].normal = { 0.0f,0.0f,-1.0f };
	triangleMesh.vertexData_[2].position = { 0.5f,-0.5f,0.0f,1.0f };
	triangleMesh.vertexData_[2].texcoord = { 1.0f,1.0f };
	triangleMesh.vertexData_[2].normal = { 0.0f,0.0f,-1.0f };

	triangleMesh.indexResource_ = nullptr;
	triangleMesh.indexBufferView_ = {}; // すべてゼロで初期化

	triangleMesh.indexCount = 3;

	meshes_[MeshType::Triangle] = triangleMesh;
}


void MeshManager::CreateLine(GraphicsDevice* graphicsDevice) {
	MeshResource lineMesh;

	uint32_t vertexCount = 2;
	lineMesh.vertexResource_ = graphicsDevice->CreateBufferResource(sizeof(VertexData) * vertexCount);

	lineMesh.vertexBufferView_.BufferLocation = lineMesh.vertexResource_->GetGPUVirtualAddress();
	lineMesh.vertexBufferView_.SizeInBytes = sizeof(VertexData) * vertexCount;
	lineMesh.vertexBufferView_.StrideInBytes = sizeof(VertexData);
	lineMesh.vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&lineMesh.vertexData_));

	lineMesh.vertexData_[0].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	lineMesh.vertexData_[0].texcoord = { 0.0f, 1.0f };
	lineMesh.vertexData_[0].normal = { 0.0f, 0.0f, -1.0f };
	lineMesh.vertexData_[1].position = { 1.0f, 0.0f, 0.0f, 1.0f };
	lineMesh.vertexData_[1].texcoord = { 1.0f, 0.0f };
	lineMesh.vertexData_[1].normal = { 0.0f, 0.0f, -1.0f };

	lineMesh.indexResource_ = nullptr;
	lineMesh.indexBufferView_ = {};

	meshes_[MeshType::Line] = lineMesh;
}


void MeshManager::CreateSphere(GraphicsDevice* graphicsDevice) {

	//==============vertex==============
	MeshResource sphereMesh; 
	uint32_t vertexCount = kSphereSubdivision_ * kSphereSubdivision_ * 4;
	uint32_t vertexIndexCount = kSphereSubdivision_ * kSphereSubdivision_ * 6;

	sphereMesh.vertexResource_ = graphicsDevice->CreateBufferResource(sizeof(VertexData) * vertexCount);

	sphereMesh.vertexBufferView_.BufferLocation = sphereMesh.vertexResource_->GetGPUVirtualAddress();
	sphereMesh.vertexBufferView_.SizeInBytes = sizeof(VertexData) * vertexCount;
	sphereMesh.vertexBufferView_.StrideInBytes = sizeof(VertexData);

	//書きこむためのアドレスを取得
	sphereMesh.vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&sphereMesh.vertexData_));


	//==============index==============

	sphereMesh.indexResource_ = graphicsDevice->CreateBufferResource(sizeof(uint32_t) * vertexIndexCount);

	sphereMesh.indexBufferView_.BufferLocation = sphereMesh.indexResource_->GetGPUVirtualAddress();
	sphereMesh.indexBufferView_.SizeInBytes = sizeof(uint32_t) * vertexIndexCount;
	sphereMesh.indexBufferView_.Format = DXGI_FORMAT_R32_UINT;//indexはuint32_tとする

	sphereMesh.indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&sphereMesh.indexData_));


	//==============Dataの埋め込み==============

	const float theta = float(std::numbers::pi);
	const float phi = 2.0f * float(std::numbers::pi);
	const float kLatEvery = theta / float(kSphereSubdivision_);//θd
	const float kLonEvery = phi / float(kSphereSubdivision_);//φd

	for (uint32_t latIndex = 0; latIndex < kSphereSubdivision_; latIndex++) {
		float lat = -float(std::numbers::pi) / 2.0f + kLatEvery * float(latIndex);//現在の経度
		for (uint32_t lonIndex = 0; lonIndex < kSphereSubdivision_; lonIndex++) {
			uint32_t start = (latIndex * kSphereSubdivision_ + lonIndex) * 4;
			float lon = float(lonIndex) * kLonEvery;//現在の緯度

			//a
			sphereMesh.vertexData_[start].position.x = std::cosf(lat) * std::cosf(lon);
			sphereMesh.vertexData_[start].position.y = std::sinf(lat);
			sphereMesh.vertexData_[start].position.z = std::cosf(lat) * std::sinf(lon);
			sphereMesh.vertexData_[start].position.w = 1.0f;

			float u = float(lonIndex) / float(kSphereSubdivision_);
			float v = 1.0f - float(latIndex) / float(kSphereSubdivision_);
			sphereMesh.vertexData_[start].texcoord.x = u;
			sphereMesh.vertexData_[start].texcoord.y = v;

			//b
			sphereMesh.vertexData_[start + 1].position.x = std::cosf(lat + kLatEvery) * std::cosf(lon);
			sphereMesh.vertexData_[start + 1].position.y = std::sinf(lat + kLatEvery);
			sphereMesh.vertexData_[start + 1].position.z = std::cosf(lat + kLatEvery) * std::sinf(lon);
			sphereMesh.vertexData_[start + 1].position.w = 1.0f;

			u = float(lonIndex) / float(kSphereSubdivision_);
			v = 1.0f - float(latIndex + 1) / float(kSphereSubdivision_);
			sphereMesh.vertexData_[start + 1].texcoord.x = u;
			sphereMesh.vertexData_[start + 1].texcoord.y = v;

			//c
			sphereMesh.vertexData_[start + 2].position.x = std::cosf(lat) * std::cosf(lon + kLonEvery);
			sphereMesh.vertexData_[start + 2].position.y = std::sinf(lat);
			sphereMesh.vertexData_[start + 2].position.z = std::cosf(lat) * std::sinf(lon + kLonEvery);
			sphereMesh.vertexData_[start + 2].position.w = 1.0f;

			u = float(lonIndex + 1) / float(kSphereSubdivision_);
			v = 1.0f - float(latIndex) / float(kSphereSubdivision_);
			sphereMesh.vertexData_[start + 2].texcoord.x = u;
			sphereMesh.vertexData_[start + 2].texcoord.y = v;


			//d
			sphereMesh.vertexData_[start + 3].position.x = std::cosf(lat + kLatEvery) * std::cosf(lon + kLonEvery);
			sphereMesh.vertexData_[start + 3].position.y = std::sinf(lat + kLatEvery);
			sphereMesh.vertexData_[start + 3].position.z = std::cosf(lat + kLatEvery) * std::sinf(lon + kLonEvery);
			sphereMesh.vertexData_[start + 3].position.w = 1.0f;

			u = float(lonIndex + 1) / float(kSphereSubdivision_);
			v = 1.0f - float(latIndex + 1) / float(kSphereSubdivision_);
			sphereMesh.vertexData_[start + 3].texcoord.x = u;
			sphereMesh.vertexData_[start + 3].texcoord.y = v;

			for (uint32_t i = 0; i < 4; i++) {
				sphereMesh.vertexData_[start + i].normal.x = sphereMesh.vertexData_[start + i].position.x;
				sphereMesh.vertexData_[start + i].normal.y = sphereMesh.vertexData_[start + i].position.y;
				sphereMesh.vertexData_[start + i].normal.z = sphereMesh.vertexData_[start + i].position.z;
			}

			uint32_t iStart = (latIndex * kSphereSubdivision_ + lonIndex) * 6;
			uint32_t vStart = (latIndex * kSphereSubdivision_ + lonIndex) * 4;

			sphereMesh.indexData_[iStart] = vStart + 0;
			sphereMesh.indexData_[iStart + 1] = vStart + 1;
			sphereMesh.indexData_[iStart + 2] = vStart + 2;
			sphereMesh.indexData_[iStart + 3] = vStart + 1;
			sphereMesh.indexData_[iStart + 4] = vStart + 3;
			sphereMesh.indexData_[iStart + 5] = vStart + 2;
		}
	}


	sphereMesh.indexCount = vertexIndexCount;

	meshes_[MeshType::Sphere] = sphereMesh;
}