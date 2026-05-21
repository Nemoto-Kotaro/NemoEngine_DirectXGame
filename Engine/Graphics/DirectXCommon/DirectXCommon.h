#pragma once
#include <Windows.h>
#include <cstdint>
#include <wrl.h>

#include <d3d12.h>
#include <dxgi1_6.h>
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"


class DirectXCommon {
public:


	void Initialize(HWND hwnd, int32_t width, int32_t height);

	void Finalize();

	void WaitForGPU();

	void BeginFrame();

	void EndFrame();

	ID3D12Device* GetDevice() const { return device_.Get(); }

	ID3D12GraphicsCommandList* GetCommandList() const { return commandList_.Get(); }


private:



	//ディスクリプタヒープを生成
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(const Microsoft::WRL::ComPtr<ID3D12Device>& device,
		D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);




	//DepthStencilTextureの生成
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(const Microsoft::WRL::ComPtr<ID3D12Device>& device, int32_t width, int32_t height);


	void InitializeDevice();

	void InitializeCommand();

	void InitializeSwapChain();

	void InitializeDescriptorHeap();

	void InitializeDepthStencilResource();

	void InitializeFence();

	void InitializeDXC();

	void InitializeViewport();

private:

	// DXGI
	Microsoft::WRL::ComPtr<IDXGIFactory7> dxgiFactory_;
	Microsoft::WRL::ComPtr<IDXGIAdapter4> useAdapter_;

	// Device
	Microsoft::WRL::ComPtr<ID3D12Device> device_;

	// Command
	Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator_;
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;

	// SwapChain
	Microsoft::WRL::ComPtr<IDXGISwapChain4> swapChain_;

	// RTV
	DescriptorAllocator rtvDescriptorAllocator_;
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle_[2];

	// SRV
	DescriptorAllocator srvDescriptorAllocator_;

	// DSV
	DescriptorAllocator dsvDescriptorAllocator_;
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_;




	// BackBuffer
	Microsoft::WRL::ComPtr<ID3D12Resource> swapChainResources_[2];

	// depthStencilResource
	Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;

	// Fence
	Microsoft::WRL::ComPtr<ID3D12Fence> fence_;


	Microsoft::WRL::ComPtr<IDxcUtils> dxcUtils_;
	Microsoft::WRL::ComPtr<IDxcCompiler3> dxcCompiler_;
	Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler_;

	//ビューポートとシザー
	D3D12_VIEWPORT viewport_{};
	D3D12_RECT scissorRect_{};

	uint64_t fenceValue_ = 0;

	HANDLE fenceEvent_ = nullptr;


	UINT frameBackBufferIndex_;

	// Window
	HWND hwnd_ = nullptr;

	int32_t clientWidth_ = 0;
	int32_t clientHeight_ = 0;



	//ImGuiの初期化必要なので保存
	DXGI_FORMAT rtvFormat_;
	uint32_t bufferCount_;

	GraphicsCommandContext ctx_;

public:

	DescriptorAllocator& GetSRVAllcetor() { return srvDescriptorAllocator_; };
	DescriptorAllocator& GetRTVAllcetor() { return rtvDescriptorAllocator_; };
	DescriptorAllocator& GetDSVAllcetor() { return dsvDescriptorAllocator_; };
	IDXGISwapChain4* GetSwapChain()const { return swapChain_.Get(); };

	//ゲッター
	ShaderCompilerContext GetShaderCompilerContext() const { return ShaderCompilerContext{ dxcUtils_.Get(),dxcCompiler_.Get(),includeHandler_.Get() }; };
	GraphicsCommandContext& GetGraphicsCommandContext() { return ctx_; };

	ImGuiInitDesc GetImGuiInitDesc() {
		return ImGuiInitDesc{ device_.Get(),rtvFormat_, bufferCount_,srvDescriptorAllocator_ };
	};

