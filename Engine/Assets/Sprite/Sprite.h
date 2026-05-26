#pragma once
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"
#include "Engine/Assets/Texture/Texture.h"
#include "Engine/Math/Math.h"
#include "Engine/Graphics/Camera/Camera.h"

class SpriteResource {
public:
	SpriteResource();
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_;
	D3D12_INDEX_BUFFER_VIEW indexBufferView_;
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	VertexData* vertexData_ = nullptr;
	Material* materialData_ = nullptr;
	uint32_t* indexData_ = nullptr;

};

class Sprite {
	friend class Renderer;
public:
	Sprite();

	Vector4 color_ = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
	Transform2D uvTransform_ = { {1.0f,1.0f},0.0f,{0.0f,0.0f} };
	Transform2D transform_ = { {1.0f,1.0f},0.0f,{0.0f,0.0f} };
	Texture texture_;
	uint32_t layerMask_ = RenderLayer::Layer_UI;

	//左上原点に変更
	void SetAnchorTopLeft();

	//中央原点に変更
	void SetAnchorCenter();
private:

	void UpdateGPUData();

	SpriteResource resource_;
};


