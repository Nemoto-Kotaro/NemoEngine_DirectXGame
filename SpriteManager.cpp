#include "SpriteManager.h"

void SpriteManager::Initialize(GraphicsDevice* graphicsDevice) {
	graphicsDevice_ = graphicsDevice;
}

Sprite SpriteManager::Load() {

	Sprite sprite;
	//---------スプライト用の頂点リソース---------
	sprite.vertexResource_ = graphicsDevice_->CreateBufferResource(sizeof(VertexData) * 6);


	//リソースの先頭をアドレスから使う
	sprite.vertexBufferView_.BufferLocation = sprite.vertexResource_->GetGPUVirtualAddress();
	//使用するリソースのサイズは頂点分のサイズ
	sprite.vertexBufferView_.SizeInBytes = sizeof(VertexData) * 4;
	//1頂点あたりのサイズ
	sprite.vertexBufferView_.StrideInBytes = sizeof(VertexData);

	sprite.vertexData_ = nullptr;
	sprite.vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&sprite.vertexData_));

	//四角形
	sprite.vertexData_[0].position = { -0.5f,  0.5f, 0.0f, 1.0f };
	sprite.vertexData_[0].texcoord = { 0.0f,1.0f };
	sprite.vertexData_[0].normal = { 0.0f,0.0f,-1.0f };
	sprite.vertexData_[1].position = { -0.5f, -0.5f, 0.0f, 1.0f };
	sprite.vertexData_[1].texcoord = { 0.0f,0.0f };
	sprite.vertexData_[1].normal = { 0.0f,0.0f,-1.0f };
	sprite.vertexData_[2].position = { 0.5f,  0.5f, 0.0f, 1.0f };
	sprite.vertexData_[2].texcoord = { 1.0f,1.0f };
	sprite.vertexData_[2].normal = { 0.0f,0.0f,-1.0f };
	sprite.vertexData_[3].position = { 0.5f, -0.5f, 0.0f, 1.0f };
	sprite.vertexData_[3].texcoord = { 1.0f,0.0f };
	sprite.vertexData_[3].normal = { 0.0f,0.0f,-1.0f };

	//---------indexリソース---------
	sprite.indexResource_ = graphicsDevice_->CreateBufferResource(sizeof(uint32_t) * 6);

	sprite.indexBufferView_.BufferLocation = sprite.indexResource_->GetGPUVirtualAddress();//リソースの先頭アドレスから使う
	sprite.indexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;//index6つ分のサイズ
	sprite.indexBufferView_.Format = DXGI_FORMAT_R32_UINT;//indexはuint32_tとする

	sprite.indexData_ = nullptr;
	sprite.indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&sprite.indexData_));
	sprite.indexData_[0] = 0; sprite.indexData_[1] = 1; sprite.indexData_[2] = 2;
	sprite.indexData_[3] = 1; sprite.indexData_[4] = 3; sprite.indexData_[5] = 2;


	//---------マテリアル用のリソースを作る---------
	sprite.materialResource_ = graphicsDevice_->CreateBufferResource(sizeof(Material));
	//マテリアル用にデータを書き込む
	sprite.materialData_ = nullptr;
	//書きこむためのアドレス取得
	sprite.materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&sprite.materialData_));

	//初期色は白
	sprite.materialData_->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
	sprite.materialData_->enableLighting = false;
	sprite.materialData_->uvTransform = MatrixMath::MakeIdentity4x4();

	return sprite;
}