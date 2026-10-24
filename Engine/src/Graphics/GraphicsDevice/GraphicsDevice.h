#pragma once

#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <NemoEngine/Core/Logger/Logger.h>

#include "externals/DirectXTex/DirectXTex.h"

//簡易クラス
//ファイル分けするほどでもないしこのクラスの要素なのでここ
namespace NemoEngine {

class DescriptorAllocator {
public:
	static constexpr uint32_t kInvalidIndex = UINT32_MAX;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> heap;
	uint32_t descriptorSize = 0;
	uint32_t currentIndex = 0;

	uint32_t Allocate() {
		if (!heap || currentIndex >= heap->GetDesc().NumDescriptors) {
			Logger::Log("Descriptor heap is full or uninitialized\n");
			return kInvalidIndex;
		}
		return currentIndex++;
	}


	//ディスクリプターハンドルの取得関数CPUとGPU
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(uint32_t index);
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(uint32_t index);
};


class GraphicsDevice {
public:
	void Initialize();
	void Finalize();

	ID3D12Device* GetDevice() const { return device_.Get(); }
	IDXGIFactory7* GetDXGIFactory() const { return dxgiFactory_.Get(); }
	ID3D12CommandQueue* GetCommandQueue() { return commandQueue_.Get(); };
	DescriptorAllocator* GetSRVAllocator() { return &srvDescriptorAllocator_; };
	DescriptorAllocator* GetRTVAllocator() { return &rtvDescriptorAllocator_; };
	DescriptorAllocator* GetDSVAllocator() { return &dsvDescriptorAllocator_; };
	uint64_t GetCompletedFence() { return fence_->GetCompletedValue(); };


	void Submit(ID3D12CommandList* list);
	uint64_t Signal();
	void Flush();
	void WaitForGPU(uint64_t fenceValue);

	Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource(const DirectX::TexMetadata& metadata);
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(size_t sizeInBytes);
	void CreateShaderResourceView(ID3D12Resource* pResource, const D3D12_SHADER_RESOURCE_VIEW_DESC* srvDesc, D3D12_CPU_DESCRIPTOR_HANDLE textureSrvHandleCPU);

private:
	Microsoft::WRL::ComPtr<IDXGIFactory7> dxgiFactory_ = nullptr;
	Microsoft::WRL::ComPtr<IDXGIAdapter4> useAdapter_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Device> device_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12InfoQueue> infoQueue_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Fence> fence_;
	uint64_t fenceValue_ = 0;
	HANDLE fenceEvent_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;

	DescriptorAllocator rtvDescriptorAllocator_;
	DescriptorAllocator srvDescriptorAllocator_;
	DescriptorAllocator dsvDescriptorAllocator_;

	void InitializeDevice();
	void InitializeFence();

	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(const Microsoft::WRL::ComPtr<ID3D12Device>& device,
		D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);
};


} // namespace NemoEngine
