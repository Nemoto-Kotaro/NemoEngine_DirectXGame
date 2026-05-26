#include "Sprite.h"
#include "Engine/Engine.h"
#include "Engine/Debug/DebugUtility/DebugUtility.h"


SpriteResource::SpriteResource() {
	GraphicsDevice* graphicsDevice = OriginalEngine::GetGraphicsDevice();

	//---------スプライト用の頂点リソース---------
	vertexResource_ = graphicsDevice->CreateBufferResource(sizeof(VertexData) * 6);


	//リソースの先頭をアドレスから使う
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	//使用するリソースのサイズは頂点分のサイズ
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 4;
	//1頂点あたりのサイズ
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	vertexData_ = nullptr;
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));

	//四角形
	vertexData_[0].position = { -0.5f,  0.5f, 0.0f, 1.0f };
	vertexData_[0].texcoord = { 0.0f,1.0f };
	vertexData_[0].normal = { 0.0f,0.0f,-1.0f };
	vertexData_[1].position = { -0.5f, -0.5f, 0.0f, 1.0f };
	vertexData_[1].texcoord = { 0.0f,0.0f };
	vertexData_[1].normal = { 0.0f,0.0f,-1.0f };
	vertexData_[2].position = { 0.5f,  0.5f, 0.0f, 1.0f };
	vertexData_[2].texcoord = { 1.0f,1.0f };
	vertexData_[2].normal = { 0.0f,0.0f,-1.0f };
	vertexData_[3].position = { 0.5f, -0.5f, 0.0f, 1.0f };
	vertexData_[3].texcoord = { 1.0f,0.0f };
	vertexData_[3].normal = { 0.0f,0.0f,-1.0f };

	//---------indexリソース---------
	indexResource_ = graphicsDevice->CreateBufferResource(sizeof(uint32_t) * 6);

	indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();//リソースの先頭アドレスから使う
	indexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;//index6つ分のサイズ
	indexBufferView_.Format = DXGI_FORMAT_R32_UINT;//indexはuint32_tとする

	indexData_ = nullptr;
	indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));
	indexData_[0] = 0; indexData_[1] = 1; indexData_[2] = 2;
	indexData_[3] = 1; indexData_[4] = 3; indexData_[5] = 2;


	//---------マテリアル用のリソースを作る---------
	materialResource_ = graphicsDevice->CreateBufferResource(sizeof(Material));
	//マテリアル用にデータを書き込む
	materialData_ = nullptr;
	//書きこむためのアドレス取得
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));

	//初期色は白
	materialData_->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
	materialData_->enableLighting = false;
	materialData_->uvTransform = MatrixMath::MakeIdentity4x4();
}

Sprite::Sprite() {
	texture_ = OriginalEngine::GetWhite1x1Texture();
}

void Sprite::UpdateGPUData() {
	resource_.materialData_->color = color_;
	resource_.materialData_->uvTransform = Make2DAffineMatrix(uvTransform_);
}

void Sprite::SetAnchorTopLeft() {
	resource_.vertexData_[0].position = { 0.0f,  1.0f, 0.0f, 1.0f };
	resource_.vertexData_[1].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	resource_.vertexData_[2].position = { 1.0f,  1.0f, 0.0f, 1.0f };
	resource_.vertexData_[3].position = { 1.0f, 0.0f, 0.0f, 1.0f };
}

void Sprite::SetAnchorCenter() {
	resource_.vertexData_[0].position = { -0.5f,  0.5f, 0.0f, 1.0f };
	resource_.vertexData_[1].position = { -0.5f, -0.5f, 0.0f, 1.0f };
	resource_.vertexData_[2].position = { 0.5f,  0.5f, 0.0f, 1.0f };
	resource_.vertexData_[3].position = { 0.5f, -0.5f, 0.0f, 1.0f };
}