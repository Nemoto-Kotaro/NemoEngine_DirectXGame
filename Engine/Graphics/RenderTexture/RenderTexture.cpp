#include "RenderTexture.h"
#include <cassert>

void RenderTexture::Create(ID3D12Device* device, uint32_t width, uint32_t height, DXGI_FORMAT format) {
	width_ = width;
	height_ = height;
	format_ = format;

	//TextureResource作成
	CreateResource(device);
}



void RenderTexture::Release() {

}



//==================================
// リソースの作成
//==================================

void RenderTexture::CreateResource(ID3D12Device* device) {
	D3D12_RESOURCE_DESC resourceDesc{};
	//2DTexture
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	//1枚
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.Width = width_;
	resourceDesc.Height = height_;
	//Mip不要
	resourceDesc.MipLevels = 1;
	resourceDesc.Format = format_;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
	//利用するHeapの設定
	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

	//RenderTargetをClearするときの最適化情報
	D3D12_CLEAR_VALUE clearValue{};
	clearValue.Format = format_;
	//黒
	clearValue.Color[0] = 0.0f;
	clearValue.Color[1] = 0.0f;
	clearValue.Color[2] = 0.0f;
	clearValue.Color[3] = 1.0f;

	HRESULT hr = device->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_RENDER_TARGET,//描画先として使う
		&clearValue,
		IID_PPV_ARGS(&resource_));
	assert(SUCCEEDED(hr));
}





void RenderTexture::CreateViews(ID3D12Device* device, DescriptorAllocator* rtvAllocator, DescriptorAllocator* srvAllocator) {

	//============RTVの作成==============
	uint32_t rtvIndex = rtvAllocator->Allocate();

	rtvCPUHandle_ = GetCPUDescriptorHandle(rtvAllocator,rtvIndex);

	D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
	rtvDesc.Format = format_;
	rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;

	device->CreateRenderTargetView(resource_.Get(),&rtvDesc,rtvCPUHandle_);

	//============SRVの作成==============

	uint32_t srvIndex = srvAllocator->Allocate();

	srvGPUHandle_ = GetGPUDescriptorHandle(srvAllocator, srvIndex);
	D3D12_CPU_DESCRIPTOR_HANDLE srvCPUHandle_ = GetCPUDescriptorHandle(srvAllocator, srvIndex);

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = format_;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.Texture2D.MipLevels = 1;

	device->CreateShaderResourceView(resource_.Get(),&srvDesc, srvCPUHandle_);
}


//==================================
// 描画と読み取りの切り替え
//==================================

void RenderTexture::TransitionToRT(ID3D12GraphicsCommandList* commandList) {
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = resource_.Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;

	commandList->ResourceBarrier(1, &barrier);
}


void RenderTexture::TransitionToSRV(ID3D12GraphicsCommandList* commandList) {
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = resource_.Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

	commandList->ResourceBarrier(1, &barrier);
}