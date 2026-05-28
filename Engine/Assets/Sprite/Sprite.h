#pragma once
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"
#include "Engine/Assets/Texture/Texture.h"
#include "Engine/Math/Math.h"

class SpriteResource {
public:
	SpriteResource();
	MeshResource* meshResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;

};

class Sprite {
public:
	Sprite();

	Vector4 color_ = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
	Transform2D uvTransform_ = { {1.0f,1.0f},0.0f,{0.0f,0.0f} };
	Transform2D transform_ = { {1.0f,1.0f},0.0f,{0.0f,0.0f} };
	Texture texture_;
	uint32_t layerMask_ = RenderLayer::Layer_UI;

	void UpdateGPUData();
	SpriteResource* GetSpriteResource() { return &resource_; };

private:


	SpriteResource resource_;
};


