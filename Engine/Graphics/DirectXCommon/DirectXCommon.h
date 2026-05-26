#pragma once
#include <Windows.h>
#include <cstdint>
#include <wrl.h>
#include <array>

#include <d3d12.h>
#include <dxgi1_6.h>
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"


class DirectXCommon {
public:

	void Initialize(HWND hwnd, int32_t width, int32_t height, GraphicsDevice* graphicsDevice);

	void Finalize();


	void BeginFrame();

	void EndFrame();


	ID3D12GraphicsCommandList* GetFrameCommandList() const { return frames_[frameIndex_].commandList.Get(); }
	FrameContext* GetcurrentFrame() { return &frames_[frameIndex_]; }


private:

	Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(ID3D12Device* device, int32_t width, int32_t height);

	//DepthStencilTextureの生成
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(const Microsoft::WRL::ComPtr<ID3D12Device>& device, int32_t width, int32_t height);



	void InitializeCommand();

	void InitializeSwapChain();


	void InitializeFrameContex();

	void InitializeDepthStencilResource();

	void InitializeDXC();

	void InitializeViewport();

private:

	// DXGI
	IDXGIFactory7* dxgiFactory_ = nullptr;

	GraphicsDevice* graphicsDevice_ = nullptr;

	// Device
	ID3D12Device* device_ = nullptr;

	// Command
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> uploadCommandList_;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> uploadCommandAllocator_;

	std::array<FrameContext, 2> frames_;

	// SwapChain
	Microsoft::WRL::ComPtr<IDXGISwapChain4> swapChain_;

	// BackBuffer
	uint32_t frameIndex_ = 0;

	//ImGuiの初期化必要なので保存
	uint32_t bufferCount_;

	uint32_t clientWidth_;
	uint32_t clientHeight_;




	//DXC
	Microsoft::WRL::ComPtr<IDxcUtils> dxcUtils_;
	Microsoft::WRL::ComPtr<IDxcCompiler3> dxcCompiler_;
	Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler_;



	// RTV
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle_[2];


	// DSV
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_;

	// depthStencilResource
	Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;

	//ビューポートとシザー
	D3D12_VIEWPORT viewport_{};
	D3D12_RECT scissorRect_{};


	// Window
	HWND hwnd_ = nullptr;

public:

	//ゲッター
	IDXGISwapChain4* GetSwapChain()const { return swapChain_.Get(); };
	ShaderCompilerContext GetShaderCompilerContext() const { return ShaderCompilerContext{ dxcUtils_.Get(),dxcCompiler_.Get(),includeHandler_.Get() }; };
	GraphicsCommandContext GetUploadCommand() { return GraphicsCommandContext(uploadCommandList_.Get(), uploadCommandAllocator_.Get()); };


	D3D12_VIEWPORT* GetViewport() { return &viewport_; }
	D3D12_RECT* GetScissorRect() { return &scissorRect_; }
	D3D12_CPU_DESCRIPTOR_HANDLE* GetDSVHandle() { return &dsvHandle_; };

	ImGuiInitDesc GetImGuiInitDesc() { return ImGuiInitDesc{ graphicsDevice_->GetDevice(),bufferCount_,graphicsDevice_->GetSRVAllocator() }; };

};