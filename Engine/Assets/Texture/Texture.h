#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <cstdint>

struct Texture {
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle() const { return handle; };
private:
	friend class TextureManager;
	D3D12_GPU_DESCRIPTOR_HANDLE handle;
};



class TextureResource {
public:

	ID3D12Resource* GetResource() const { return resource_.Get(); };
	uint32_t GetSrvIndex() const { return srvIndex_; }

private:
	friend class TextureManager;
	Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
	uint32_t srvIndex_ = 0;
};

