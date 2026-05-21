#include <d3d12.h>
#include <wrl.h>
#include <cstdint>



class RenderTexture {

public:

	void Create(ID3D12Device* device, uint32_t width, uint32_t height, DXGI_FORMAT format);
	void Release();


	D3D12_CPU_DESCRIPTOR_HANDLE GetRTV();
	D3D12_GPU_DESCRIPTOR_HANDLE GetSRV();

private:

	void CreateResource(ID3D12Device* device);
	void CreateRTV(ID3D12Device* device, ID3D12DescriptorHeap* rtvHeap, uint32_t descriptorSize, uint32_t index);

private:

	uint32_t width_ = 0;
	uint32_t height_ = 0;

	DXGI_FORMAT format_ = DXGI_FORMAT_R8G8B8A8_UNORM;

	Microsoft::WRL::ComPtr<ID3D12Resource> resource_;

	D3D12_CPU_DESCRIPTOR_HANDLE rtvCPUHandle_{};
	D3D12_GPU_DESCRIPTOR_HANDLE srvGPUHandle_{};
	D3D12_CPU_DESCRIPTOR_HANDLE srvCPUHandle_{};

	D3D12_VIEWPORT viewport_{};
	D3D12_RECT scissorRect_{};
};