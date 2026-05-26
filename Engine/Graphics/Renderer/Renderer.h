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
		ModelResource* resource;
		Texture* texture;
		uint32_t layerMask;
		Matrix4x4 world;
	};

	struct RenderSpriteItem {
		PSOType psoType;
		SpriteResource* resource;
		Texture* texture;
		uint32_t layerMask;
		Matrix4x4 world;
	};


public:

	void Initialize(GraphicsDevice* graphicsDevice, DirectXCommon* directXCommon, TextureManager* textureManager, WindowSize resolution, WindowSize clientSize);

	void BeginFrame(ID3D12GraphicsCommandList* commandList);
	void Render(FrameContext* cureentFrame, D3D12_VIEWPORT* viewport, D3D12_RECT* scissorRect, D3D12_CPU_DESCRIPTOR_HANDLE* dsvHandle);


	void Flush(FrameContext* cureentFrame, Camera* camera);

	void SetPSOType(PSOType psoType);
	void SetCamera(Camera& camera);

	void SetLight(DirectionalLight& light);
	void Submit(Model& model);
	void Submit(Sprite& sprite);

	Texture GetWhite1x1Texture() { return whiteTexture_; };

private:
	bool isDebugWindow_ = false;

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

	//デフォルトのテクスチャ
	Texture whiteTexture_;


private:
	WindowSize windowSize_;
	
	//全画面時に書きこむ画像
	D3D12_VERTEX_BUFFER_VIEW screenVertexBufferView_;
	D3D12_INDEX_BUFFER_VIEW screenIndexBufferView_;
	Microsoft::WRL::ComPtr<ID3D12Resource> screenVertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> screenIndexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> screenMaterialResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> screenWVPResource_;
	VertexData* screenVertexData_ = nullptr;
	Material* screenMaterialData_ = nullptr;
	uint32_t* screenIndexData_ = nullptr;
	TransformationMatrix* screenWVPData_ = nullptr;

	void ScreenResource(GraphicsDevice* graphicsDevice);


	//wvp定数バッファ
	static const uint32_t kMaxDrawCount = 1024; // 1フレームに描画できる最大数
	static const uint32_t kFrameCount = 2; // swapchain数

	//大きめに確保
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_[kFrameCount];
	TransformationMatrix* wvpData_[kFrameCount] = { nullptr };

	//フレーム中、何枚描画したかのカウンタ(いまはwvpカウント用)
	uint32_t currentDrawIndex_ = 0;
};

