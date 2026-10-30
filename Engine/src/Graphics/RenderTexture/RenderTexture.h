#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <NemoEngine/Core/EngineSetting/EngineSetting.h>

namespace NemoEngine {

class GraphicsDevice;
class DescriptorAllocator;

class RenderTexture {

public:

	void Create(ID3D12Device* device, WindowSize size, GraphicsDevice* graphicsDevice, bool withDepth = true, bool transparentBackground = false);
	void Release();



	ID3D12Resource* GetResource() const { return resource_.Get(); }
	D3D12_VIEWPORT* GetViewport() { return &viewport_; }
	D3D12_RECT* GetScissorRect() { return &scissorRect_; }
	D3D12_CPU_DESCRIPTOR_HANDLE* GetRTVCPU() { return &rtvCPUHandle_; };
	D3D12_GPU_DESCRIPTOR_HANDLE* GetSRVGPU() { return &srvGPUHandle_; };
	D3D12_CPU_DESCRIPTOR_HANDLE* GetDSVCPU() { return &dsvCPUHandle_; };
	D3D12_GPU_DESCRIPTOR_HANDLE* GetDepthSRVGPU() { return &depthSrvGPUHandle_; }
	bool HasDepth() const { return depthStencilResource_ != nullptr; }

	void TransitionToBarrier(D3D12_RESOURCE_STATES stateBefore, D3D12_RESOURCE_STATES stateAfter, ID3D12GraphicsCommandList* commandList);
	void TransitionDepthToBarrier(D3D12_RESOURCE_STATES stateBefore, D3D12_RESOURCE_STATES stateAfter, ID3D12GraphicsCommandList* commandList);

private:

	void CreateResource(ID3D12Device* device);
	void CreateViews(ID3D12Device* device, DescriptorAllocator* rtvAllocator, DescriptorAllocator* srvAllocator);
	void CreateDepthStencilView(ID3D12Device* device, DescriptorAllocator* dsvAllocator);
	void CreateViewport();
private:

	Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(ID3D12Device* device, int32_t width, int32_t height);

	uint32_t width_ = 0;
	uint32_t height_ = 0;

	DXGI_FORMAT format_ = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	bool transparentBackground_ = false;

	Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;

	D3D12_CPU_DESCRIPTOR_HANDLE rtvCPUHandle_{};
	D3D12_GPU_DESCRIPTOR_HANDLE srvGPUHandle_{};
	D3D12_CPU_DESCRIPTOR_HANDLE srvCPUHandle_{};
	D3D12_CPU_DESCRIPTOR_HANDLE dsvCPUHandle_{};
	D3D12_GPU_DESCRIPTOR_HANDLE depthSrvGPUHandle_{};

	D3D12_VIEWPORT viewport_;
	D3D12_RECT scissorRect_;
};

} // namespace NemoEngine
