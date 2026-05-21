#include "RenderTexture.h"
#include <cassert>

void RenderTexture::Create(ID3D12Device* device, uint32_t width, uint32_t height, DXGI_FORMAT format) {
	width_ = width;
	height_ = height;
	format_ = format;

	//TextureResource作成
	CreateResource(device);

	D3D12_RESOURCE_DESC desc{};
	desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	desc.Width = width;
	desc.Height = height;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.Format = format;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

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


//==================================
// RTVの作成
//==================================

void RenderTexture::CreateRTV(ID3D12Device* device, ID3D12DescriptorHeap* rtvHeap, uint32_t descriptorSize, uint32_t index) {
	D3D12_CPU_DESCRIPTOR_HANDLE handle = rtvHeap->GetCPUDescriptorHandleForHeapStart();
	handle.ptr += descriptorSize * index;
	rtvCPUHandle_ = handle;

	D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
	rtvDesc.Format = format_;
	rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	device->CreateRenderTargetView(resource_.Get(), &rtvDesc, rtvCPUHandle_);
}