#pragma once
#include <d3d12.h>
#include <vector>
#include "externals/DirectXTex/DirectXTex.h"

#include "Engine/Graphics/PipelineState/PipelineState.h"
#include "Engine/Assets/Model/Model.h"
#include "Engine/Assets/Sprite/Sprite.h"
#include "Engine/Assets/DirectionalLight/DirectionalLight.h"
#include "Engine/Graphics/TextureManager/TextureManager.h"
#include "Engine/Graphics/Camera/Camera.h"


enum PSOType : uint32_t {
	PSOTypeObject3D,

	//カウント用,用途外の使用禁止
	PSOTypeCount
};

class Renderer {
public:
	struct RenderModelItem {
		Model* model;
		PSOType psoType;
		Matrix4x4 world;
		uint32_t wvpBufferIndex;//使用するwvpバッファの番号
	};

	struct RenderSpriteItem {
		Sprite* sprite;
		PSOType psoType;
		Matrix4x4 world;
		uint32_t wvpBufferIndex;//使用するwvpバッファの番号
	};

	struct RenderView {
		std::vector<RenderModelItem> renderModelQueue_;
		std::vector<RenderSpriteItem> renderSpriteQueue_;
		Camera* camera;
	};

public:

	void Initialize(ID3D12Device* device, GraphicsCommandContext& commandCtx, const ShaderCompilerContext& ctx, TextureManager* textureManager);

	Microsoft::WRL::ComPtr<ID3D12Resource> UploadTextureData(const Microsoft::WRL::ComPtr<ID3D12Resource>& texture, const DirectX::ScratchImage& mipImages);

	void BeginFrame();


	//ここはあとでPSOを切り替える形に変える

	void SetLight(DirectionalLight& light);
	void Submit(Model& model, const Transform& transform);
	void Submit(Sprite& sprite, const Transform2D& transform);

	void Flush(uint32_t frameIndex_);

	void BeginCamera(Camera& camera);
	void EndCamera(Camera& camera);

	void SetPSOType(PSOType psoType);

	Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(size_t sizeInBytes);
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource(const DirectX::TexMetadata& metadata);
	void CreateShaderResourceView(ID3D12Resource* pResource, const D3D12_SHADER_RESOURCE_VIEW_DESC* srvDesc, D3D12_CPU_DESCRIPTOR_HANDLE textureSrvHandleCPU);

private:




	void Draw(const Model& model);
	void Draw(const Sprite& sprite);


	

	std::vector<RenderView> renderViewQueue_;
	std::vector<Camera*> activeCameras_;

	DirectionalLight* renderDirectionalLight_;


	RenderView* FindView(Camera* camera);
private:
	TextureManager* textureManager_ = nullptr;
	PipelineState pso_[PSOTypeCount];
	ID3D12Device* device_;
	//ID3D12GraphicsCommandList* commandList_;
	//GraphicsCommandContext commandCtx_;
	GraphicsCommandContext* commandCtx_ = nullptr;


	PSOType psoType_ = PSOTypeObject3D;

	//wvp定数バッファ
	static const uint32_t kMaxDrawCount = 1024; // 1フレームに描画できる最大数
	static const uint32_t kFrameCount = 2; // swapchain数

	//大きめに確保
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_[kFrameCount];
	TransformationMatrix* wvpData_[kFrameCount] = { nullptr };

	//フレーム中、何枚描画したかのカウンタ
	uint32_t currentDrawIndex_ = 0;
};

