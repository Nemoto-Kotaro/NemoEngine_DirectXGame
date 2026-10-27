#include "RenderTexture.h"
#include <cassert>
#include "Graphics/GraphicsDevice/GraphicsDevice.h"
#include <NemoEngine/Core/EngineSetting/EngineSetting.h>



namespace NemoEngine {

void RenderTexture::Create(ID3D12Device* device, WindowSize size, GraphicsDevice* graphicsDevice, bool withDepth, bool transparentBackground) {
	width_ = size.width;
	height_ = size.height;
	format_ = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	transparentBackground_ = transparentBackground;

	//TextureResource作成
	CreateResource(device);
	CreateViews(device, graphicsDevice->GetRTVAllocator(), graphicsDevice->GetSRVAllocator());
	if (withDepth) {
		CreateDepthStencilView(device, graphicsDevice->GetDSVAllocator());
		const uint32_t depthSrvIndex = graphicsDevice->GetSRVAllocator()->Allocate();
		if (depthSrvIndex != DescriptorAllocator::kInvalidIndex) {
			depthSrvGPUHandle_ = graphicsDevice->GetSRVAllocator()->GetGPUDescriptorHandle(depthSrvIndex);
			D3D12_SHADER_RESOURCE_VIEW_DESC depthSrvDesc{};
			depthSrvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
			depthSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			depthSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			depthSrvDesc.Texture2D.MipLevels = 1;
			device->CreateShaderResourceView(depthStencilResource_.Get(), &depthSrvDesc, graphicsDevice->GetSRVAllocator()->GetCPUDescriptorHandle(depthSrvIndex));
		}

	}

	CreateViewport();
}



void RenderTexture::Release() {
	depthStencilResource_.Reset();
	resource_.Reset();
	rtvCPUHandle_ = {};
	srvCPUHandle_ = {};
	srvGPUHandle_ = {};
	dsvCPUHandle_ = {};
	depthSrvGPUHandle_ = {};
	viewport_ = {};
	scissorRect_ = {};
	width_ = 0;
	height_ = 0;
	transparentBackground_ = false;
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
	clearValue.Color[0] = transparentBackground_ ? 0.0f : 0.1f;
	clearValue.Color[1] = transparentBackground_ ? 0.0f : 0.25f;
	clearValue.Color[2] = transparentBackground_ ? 0.0f : 0.5f;
	clearValue.Color[3] = transparentBackground_ ? 0.0f : 1.0f;

	HRESULT hr = device->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,//描画先として使う
		&clearValue,
		IID_PPV_ARGS(&resource_));
	assert(SUCCEEDED(hr));
}




void RenderTexture::CreateViews(ID3D12Device* device, DescriptorAllocator* rtvAllocator, DescriptorAllocator* srvAllocator) {

	//============RTVの作成==============
	uint32_t rtvIndex = rtvAllocator->Allocate();
	if (rtvIndex == DescriptorAllocator::kInvalidIndex) return;

	rtvCPUHandle_ = rtvAllocator->GetCPUDescriptorHandle(rtvIndex);

	D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
	rtvDesc.Format = format_;
	rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;

	device->CreateRenderTargetView(resource_.Get(), &rtvDesc, rtvCPUHandle_);

	//============SRVの作成==============

	uint32_t srvIndex = srvAllocator->Allocate();
	if (srvIndex == DescriptorAllocator::kInvalidIndex) return;

	srvGPUHandle_ = srvAllocator->GetGPUDescriptorHandle(srvIndex);
	srvCPUHandle_ = srvAllocator->GetCPUDescriptorHandle(srvIndex);

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = format_;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.Texture2D.MipLevels = 1;

	device->CreateShaderResourceView(resource_.Get(), &srvDesc, srvCPUHandle_);
}


void RenderTexture::CreateDepthStencilView(ID3D12Device* device, DescriptorAllocator* dsvAllocator) {
	depthStencilResource_ = CreateDepthStencilTextureResource(device, width_, height_);

	//DSVの設定
	D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
	dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	//DSVHeapの先頭にDSVをつくる
	dsvCPUHandle_ = dsvAllocator->GetCPUDescriptorHandle(dsvAllocator->Allocate());
	if (dsvCPUHandle_.ptr == 0) return;
	device->CreateDepthStencilView(depthStencilResource_.Get(), &dsvDesc, dsvCPUHandle_);
}


void RenderTexture::TransitionDepthToBarrier(D3D12_RESOURCE_STATES stateBefore, D3D12_RESOURCE_STATES stateAfter, ID3D12GraphicsCommandList* commandList) {
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = depthStencilResource_.Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = stateBefore;
	barrier.Transition.StateAfter = stateAfter;
	commandList->ResourceBarrier(1, &barrier);
}

void RenderTexture::CreateViewport() {
	//ビューポートとシザー
	viewport_.Width = static_cast<float>(width_);
	viewport_.Height = static_cast<float>(height_);
	viewport_.TopLeftX = 0;
	viewport_.TopLeftY = 0;
	viewport_.MinDepth = 0.0f;
	viewport_.MaxDepth = 1.0f;

	//シザー矩形
	scissorRect_.left = 0;
	scissorRect_.right = static_cast<LONG>(width_);
	scissorRect_.top = 0;
	scissorRect_.bottom = static_cast<LONG>(height_);
}



//==================================
// 描画と読み取りの切り替え
//==================================

void RenderTexture::TransitionToBarrier(D3D12_RESOURCE_STATES stateBefore, D3D12_RESOURCE_STATES stateAfter, ID3D12GraphicsCommandList* commandList) {
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = resource_.Get();
	barrier.Transition.StateBefore = stateBefore;
	barrier.Transition.StateAfter = stateAfter;

	commandList->ResourceBarrier(1, &barrier);
}


//==================================
// デプスステンシルテクスチャリソースの作成関数
//==================================



Microsoft::WRL::ComPtr<ID3D12Resource> RenderTexture::CreateDepthStencilTextureResource(ID3D12Device* device, int32_t width, int32_t height) {
	//生成するResourceの設定
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Width = width;
	resourceDesc.Height = height;
	resourceDesc.MipLevels = 1;
	resourceDesc.DepthOrArraySize = 1;//奥行or配列textureの配列数
	resourceDesc.Format = DXGI_FORMAT_R24G8_TYPELESS;
	resourceDesc.SampleDesc.Count = 1;//サンプリングカウント1固定
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;//2次元
	resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;//DepthStencilとして利用
	//利用するHeapの設定
	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

	//深度のクリア設定
	D3D12_CLEAR_VALUE depthClearValue{};
	depthClearValue.DepthStencil.Depth = 1.0f;
	depthClearValue.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;//Resourceと同じにする

	//リソースの生成
	Microsoft::WRL::ComPtr<ID3D12Resource> resource = nullptr;
	HRESULT hr = device->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_DEPTH_WRITE,//データ転送される設定
		&depthClearValue,
		IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(hr));
	return resource;
}



} // namespace NemoEngine
