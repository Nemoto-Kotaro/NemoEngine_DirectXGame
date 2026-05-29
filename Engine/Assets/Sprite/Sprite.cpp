#include "Sprite.h"
#include "Engine/EngineCore.h"
#include "Engine/Debug/DebugUtility/DebugUtility.h"


SpriteResource::SpriteResource() {
	GraphicsDevice* graphicsDevice = OriginalEngine::GetGraphicsDevice();

	meshResource_ = OriginalEngine::GetAssetsManger()->GetMeshManager()->GetMeshResource(MeshType::Quad);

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
