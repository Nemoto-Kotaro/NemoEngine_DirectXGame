#pragma once
#include <d3d12.h>
#include <vector>
#include "externals/DirectXTex/DirectXTex.h"

#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Engine/Graphics/RenderTexture/RenderTexture.h"
#include "Engine/Graphics/PipelineState/PipelineState.h"
#include "Engine/Assets/Model/Model.h"
#include "Engine/Assets/Sprite/Sprite.h"
#include "Engine/Assets/DirectionalLight/DirectionalLight.h"

#include "Engine/Graphics/TextureManager/TextureManager.h"
#include "Engine/Graphics/DirectXCommon/DirectXCommon.h"
#include "Engine/Graphics/Camera/Camera.h"


enum PSOType : uint32_t {
	PSOTypeObject3D,

	//カウント用,用途外の使用禁止
	PSOTypeCount
};

class Renderer {
public:
	struct RenderModelItem {
		PSOType psoType;
		ModelResouce* resouce;
		Texture* texture;
		uint32_t layerMask;
		Matrix4x4 world;
		uint32_t wvpBufferIndex;//使用するwvpバッファの番号
	};

	struct RenderSpriteItem {
		PSOType psoType;
		SpriteResouce* resouce;
		Texture* texture;
		uint32_t layerMask;
		Matrix4x4 world;
		uint32_t wvpBufferIndex;//使用するwvpバッファの番号
	};


public:

	void Initialize(GraphicsDevice* graphicsDevice, DirectXCommon* directXCommon, TextureManager* textureManager, WindowSize resolution);

	void BeginFrame(ID3D12GraphicsCommandList* commandList);
	void Render(FrameContext* cureentFrame, D3D12_VIEWPORT* viewport, D3D12_RECT* scissorRect);


	void Flush(FrameContext* cureentFrame, Camera* camera);

	void SetPSOType(PSOType psoType);
	void SetCamera(Camera& camera);

	void SetLight(DirectionalLight& light);
	void Submit(Model& model);
	void Submit(Sprite& sprite);

private:


	//========基盤関係========

	TextureManager* textureManager_ = nullptr;
	PipelineState pso_[PSOTypeCount];
	RenderTexture mainSceneTexture_;

	GraphicsDevice* graphicsDevice_ = nullptr;

private:
	//========Draw関係========
	void Draw(const RenderModelItem& model, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame);
	void Draw(const RenderSpriteItem& sprite, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame);
	void DrawFullscreenQuad(ID3D12GraphicsCommandList* cmd, D3D12_GPU_DESCRIPTOR_HANDLE textureSRV);

	PSOType psoType_ = PSOTypeObject3D;

	//レンダーキュー
	std::vector<RenderModelItem> renderModelQueue_;
	std::vector<RenderSpriteItem> renderSpriteQueue_;
	std::vector<Camera*> activeCameras_;

	DirectionalLight* renderDirectionalLight_;

private:

	//wvp定数バッファ
	static const uint32_t kMaxDrawCount = 1024; // 1フレームに描画できる最大数
	static const uint32_t kFrameCount = 2; // swapchain数

	//大きめに確保
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_[kFrameCount];
	TransformationMatrix* wvpData_[kFrameCount] = { nullptr };

	//フレーム中、何枚描画したかのカウンタ(いまはwvpカウント用)
	uint32_t currentDrawIndex_ = 0;
};

