#include "DirectXCommon.h"
#include "Engine/Logger/Logger.h"

#include "externals/DirectXTex/d3dx12.h"
#include "externals/DirectXTex/DirectXTex.h"

#include <dxcapi.h>
#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dxcompiler.lib")
#pragma comment(lib, "dxguid.lib")




//==================================
//イニシャライズファイナライズ
//==================================

void DirectXCommon::Initialize(HWND hwnd, int32_t width, int32_t height, GraphicsDevice* graphicsDevice) {
	hwnd_ = hwnd;
	clientWidth_ = width;
	clientHeight_ = height;
	graphicsDevice_ = graphicsDevice;
	device_ = graphicsDevice->GetDevice();
	dxgiFactory_ = graphicsDevice->GetDXGIFactory();

	InitializeCommand();
	InitializeSwapChain();
	InitializeFrameContex();
	InitializeDepthStencilResource();
	InitializeDXC();
	InitializeViewport();

	frameIndex_ = swapChain_->GetCurrentBackBufferIndex();
}



void DirectXCommon::Finalize() {

}



//==================================
//毎フレーム処理
//==================================


void DirectXCommon::BeginFrame() {



	//これから書きこむバックバッファのインデックスを取得
	frameIndex_ = swapChain_->GetCurrentBackBufferIndex();

	Logger::Log(std::format("BeginFrame Index {}\n", frameIndex_));

	assert(frameIndex_ < 2);

	FrameContext* frame = &frames_[frameIndex_];
	assert(frame->fenceValue <= graphicsDevice_->GetCompletedFence());
	Logger::Log(std::format("BeginFrame CommandList {:p}\n", static_cast<void*>(frame->commandList.Get())));
	Logger::Log(std::format("RTV {}\n", frame->rtvHandle.ptr));
	Logger::Log(std::format("backBuffer {:p}\n", static_cast<void*>(frame->backBuffer.Get())));


	graphicsDevice_->WaitForGPU(frame->fenceValue);
	graphicsDevice_->Flush();

	HRESULT hr = frame->commandAllocator->Reset();
	assert(SUCCEEDED(hr));
	hr = frame->commandList->Reset(frame->commandAllocator.Get(), nullptr);
	assert(SUCCEEDED(hr));

	// 正しく ComPtr を直接取得して所有する
	frame->backBuffer.Reset();
	swapChain_->GetBuffer(frameIndex_, IID_PPV_ARGS(&frame->backBuffer));

	//トランジションバリアの設定
	D3D12_RESOURCE_BARRIER barrier{};
	//今回のバリアはトランジション
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	//Noneにしておく
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	//バリアを張る対象のリソース
	barrier.Transition.pResource = frame->backBuffer.Get();
	//遷移前のResourceState
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	//遷移後のResourceState
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	//トランジションバリアをはる
	frame->commandList->ResourceBarrier(1, &barrier);


	ID3D12DescriptorHeap* descriptorHeaps[] = { graphicsDevice_->GetSRVAllocator()->heap.Get() };
	frame->commandList->SetDescriptorHeaps(1, descriptorHeaps);


	//描画先のRTVを設定する
	float clearColor[] = { 0.1f,0.25f,0.5f,1.0f };//青っぽい色を指定,RGBA順
	frame->commandList->OMSetRenderTargets(1, &frame->rtvHandle, false, &dsvHandle_);
	frame->commandList->ClearRenderTargetView(frame->rtvHandle, clearColor, 0, nullptr);
	frame->commandList->ClearDepthStencilView(dsvHandle_, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

	frame->commandList->RSSetViewports(1, &viewport_);
	frame->commandList->RSSetScissorRects(1, &scissorRect_);
}


void DirectXCommon::EndFrame() {
	FrameContext* frame = &frames_[frameIndex_];
	Logger::Log(std::format("EndFrame CommandList {:p}\n", static_cast<void*>(frame->commandList.Get())));
	Logger::Log(std::format("RTV {}\n", frame->rtvHandle.ptr));
	Logger::Log(std::format("backBuffer {:p}\n", static_cast<void*>(frame->backBuffer.Get())));


	// 正しく ComPtr を直接取得して所有する
	frame->backBuffer.Reset();
	swapChain_->GetBuffer(frameIndex_, IID_PPV_ARGS(&frame->backBuffer));

	D3D12_RESOURCE_BARRIER barrier{};
	//今回のバリアはトランジション
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	//Noneにしておく
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	//バリアを張る対象のリソース
	barrier.Transition.pResource = frame->backBuffer.Get();
	//画面に書く処理は全て終わって、画面に映すため状態を遷移
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	//トランジションバリアをはる
	frame->commandList->ResourceBarrier(1, &barrier);


	//コマンドリストの内容を画定させる。全てのコマンドを積んでからCloseする
	HRESULT hr = frame->commandList->Close();
	assert(SUCCEEDED(hr));

	//GPUにコマンドリストの実行をおこなわせる
	ID3D12CommandList* commandLists[] = { frame->commandList.Get() };
	graphicsDevice_->GetCommandQueue()->ExecuteCommandLists(1, commandLists);

	/*ID3D12CommandList* commandLists[] = { frame->commandList.Get() };
	graphicsDevice_->Submit(*commandLists);*/

	frame->fenceValue = graphicsDevice_->Signal();

	//GPUとOSに画面の交換を行うように通知する
	hr = swapChain_->Present(1, 0);
	Logger::Log(std::format("Present hr {:x}\n", static_cast<uint32_t>(hr)));


}

//==================================
//DirectX初期化関数群
//==================================



/// <summary>
/// GPU作成
/// </summary>
void DirectXCommon::InitializeCommand() {
	//コマンドロケーターを生成する
	HRESULT hr = device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&uploadCommandAllocator_));
	assert(SUCCEEDED(hr));
	//コマンドリストを生成する
	hr = device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, uploadCommandAllocator_.Get(), nullptr, IID_PPV_ARGS(&uploadCommandList_));
	assert(SUCCEEDED(hr));

	uploadCommandList_->Close();


}


/// <summary>
/// スワップチェイン作成
/// </summary>
void DirectXCommon::InitializeSwapChain() {

	DXGI_SWAP_CHAIN_DESC1 swapChainDesc{};
	swapChainDesc.Width = clientWidth_;//画面のサイズ
	swapChainDesc.Height = clientHeight_;
	swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;//色の形式
	swapChainDesc.SampleDesc.Count = 1;//マルチサンプルしない
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;//描画のターゲットとして利用する
	swapChainDesc.BufferCount = 2;//ダブルバッファ
	bufferCount_ = swapChainDesc.BufferCount;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;//モニタに移したら中身を破棄
	HRESULT hr = dxgiFactory_->CreateSwapChainForHwnd(graphicsDevice_->GetCommandQueue(), hwnd_, &swapChainDesc, nullptr, nullptr, reinterpret_cast<IDXGISwapChain1**>(swapChain_.GetAddressOf()));
	assert(SUCCEEDED(hr));

}

void DirectXCommon::InitializeFrameContex() {

	HRESULT hr;
	for (uint32_t i = 0; i < 2; i++) {
		hr = swapChain_->GetBuffer(i, IID_PPV_ARGS(&frames_[i].backBuffer));
		assert(SUCCEEDED(hr));

		hr = device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&frames_[i].commandAllocator));
		assert(SUCCEEDED(hr));

		//RTVの設定
		D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
		rtvDesc.Format = rtvFormat_;//出力結果をSRGBに変換して書きこむ
		rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;//2dテクスチャとして書きこむ
		uint32_t index = graphicsDevice_->GetRTVAllocator()->Allocate();
		frames_[i].rtvHandle = GetCPUDescriptorHandle(graphicsDevice_->GetRTVAllocator(), index);

		Logger::Log(std::format("RTV Index {}\n", index));

		graphicsDevice_->GetDevice()->CreateRenderTargetView(frames_[i].backBuffer.Get(), &rtvDesc, frames_[i].rtvHandle);

		hr = device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, frames_[i].commandAllocator.Get(), nullptr, IID_PPV_ARGS(&frames_[i].commandList));
		assert(SUCCEEDED(hr));

		frames_[i].commandList->Close();
		Logger::Log(std::format("Init Frame {} RTV {} BackBuffer {:p}\n",i,frames_[i].rtvHandle.ptr,static_cast<void*>(frames_[i].backBuffer.Get())));
	}
}


void DirectXCommon::InitializeDepthStencilResource() {
	depthStencilResource_ = CreateDepthStencilTextureResource(graphicsDevice_->GetDevice(), clientWidth_, clientHeight_);

	//DSVの設定
	D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
	dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	//DSVHeapの先頭にDSVをつくる
	dsvHandle_ = GetCPUDescriptorHandle(graphicsDevice_->GetDSVAllocator(), graphicsDevice_->GetDSVAllocator()->Allocate());
	graphicsDevice_->GetDevice()->CreateDepthStencilView(depthStencilResource_.Get(), &dsvDesc, dsvHandle_);

}


/// <summary>
/// DXCの初期化
/// </summary>
void  DirectXCommon::InitializeDXC() {
	HRESULT hr = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&dxcUtils_));
	assert(SUCCEEDED(hr));
	hr = DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&dxcCompiler_));
	assert(SUCCEEDED(hr));

	hr = dxcUtils_->CreateDefaultIncludeHandler(&includeHandler_);
	assert(SUCCEEDED(hr));
}


void DirectXCommon::InitializeViewport() {
	//ビューポートとシザー
	viewport_.Width = static_cast<float>(clientWidth_);
	viewport_.Height = static_cast<float>(clientHeight_);
	viewport_.TopLeftX = 0;
	viewport_.TopLeftY = 0;
	viewport_.MinDepth = 0.0f;
	viewport_.MaxDepth = 1.0f;

	//シザー矩形
	scissorRect_.left = 0;
	scissorRect_.right = static_cast<LONG>(clientWidth_);
	scissorRect_.top = 0;
	scissorRect_.bottom = static_cast<LONG>(clientHeight_);
}



//==================================
// デプスステンシルテクスチャリソースの作成関数
//==================================

Microsoft::WRL::ComPtr<ID3D12Resource> DirectXCommon::CreateDepthStencilTextureResource(ID3D12Device* device, int32_t width, int32_t height) {
	//生成するResourceの設定
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Width = width;
	resourceDesc.Height = height;
	resourceDesc.MipLevels = 1;
	resourceDesc.DepthOrArraySize = 1;//奥行or配列textureの配列数
	resourceDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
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


