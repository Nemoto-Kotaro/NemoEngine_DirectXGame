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

void DirectXCommon::Initialize(HWND hwnd, int32_t width, int32_t height) {
	hwnd_ = hwnd;
	clientWidth_ = width;
	clientHeight_ = height;

	InitializeDevice();
	InitializeCommand();
	InitializeSwapChain();
	InitializeDescriptorHeap();
	InitializeDepthStencilResource();
	InitializeFence();
	InitializeDXC();
	InitializeViewport();


	ctx_.commandList = commandList_.Get();
	ctx_.commandQueue = commandQueue_.Get();
	ctx_.commandAllocator = commandAllocator_.Get();
	ctx_.fence = fence_.Get();
	ctx_.fenceEvent = fenceEvent_;
	ctx_.fenceValue = &fenceValue_;
}



void DirectXCommon::Finalize() {
	CloseHandle(fenceEvent_);
}



//==================================
//毎フレーム処理
//==================================


void DirectXCommon::BeginFrame() {
	HRESULT hr = commandAllocator_->Reset();
	assert(SUCCEEDED(hr));
	hr = commandList_->Reset(commandAllocator_.Get(), nullptr);
	assert(SUCCEEDED(hr));

	//これから書きこむバックバッファのインデックスを取得
	frameBackBufferIndex_ = swapChain_->GetCurrentBackBufferIndex();

	//トランジションバリアの設定
	D3D12_RESOURCE_BARRIER barrier{};
	//今回のバリアはトランジション
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	//Noneにしておく
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	//バリアを張る対象のリソース
	barrier.Transition.pResource = swapChainResources_[frameBackBufferIndex_].Get();
	//遷移前のResourceState
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	//遷移後のResourceState
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	//トランジションバリアをはる
	commandList_->ResourceBarrier(1, &barrier);

	//描画先のRTVを設定する
	float clearColor[] = { 0.1f,0.25f,0.5f,1.0f };//青っぽい色を指定,RGBA順
	commandList_->OMSetRenderTargets(1, &rtvHandle_[frameBackBufferIndex_], false, &dsvHandle_);
	commandList_->ClearRenderTargetView(rtvHandle_[frameBackBufferIndex_], clearColor, 0, nullptr);
	commandList_->ClearDepthStencilView(dsvHandle_, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);


	ID3D12DescriptorHeap* descriptorHeaps[] = { srvDescriptorAllocator_.heap.Get() };
	commandList_->SetDescriptorHeaps(1, descriptorHeaps);

	commandList_->RSSetViewports(1, &viewport_);
	commandList_->RSSetScissorRects(1, &scissorRect_);
}


void DirectXCommon::EndFrame() {
	D3D12_RESOURCE_BARRIER barrier{};
	//今回のバリアはトランジション
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	//Noneにしておく
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;


	//バリアを張る対象のリソース
	barrier.Transition.pResource = swapChainResources_[frameBackBufferIndex_].Get();
	//画面に書く処理は全て終わって、画面に映すため状態を遷移
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	//トランジションバリアをはる
	commandList_->ResourceBarrier(1, &barrier);

	//コマンドリストの内容を画定させる。全てのコマンドを積んでからCloseする
	HRESULT hr = commandList_->Close();
	assert(SUCCEEDED(hr));

	//GPUにコマンドリストの実行をおこなわせる
	ID3D12CommandList* commandLists[] = { commandList_.Get() };
	commandQueue_->ExecuteCommandLists(1, commandLists);
	//GPUとOSに画面の交換を行うように通知する
	swapChain_->Present(1, 0);


	WaitForGPU();

}

//==================================
//DirectX初期化関数群
//==================================


/// <summary>
/// Deviceの作成
/// </summary>
void DirectXCommon::InitializeDevice() {


	HRESULT hr = CreateDXGIFactory(IID_PPV_ARGS(&dxgiFactory_));
	//関数の成功をSUCCEEDEDマクロで判定
	assert(SUCCEEDED(hr));

	//使用するアダプタ変数
	for (UINT i = 0; dxgiFactory_->EnumAdapterByGpuPreference(i,
		DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&useAdapter_)) !=
		DXGI_ERROR_NOT_FOUND; ++i) {
		//アダプターの情報を取得
		DXGI_ADAPTER_DESC3 adapterDesc{};
		hr = useAdapter_->GetDesc3(&adapterDesc);
		assert(SUCCEEDED(hr));//取得できてないとまずいので判定
		if (!(adapterDesc.Flags & DXGI_ADAPTER_FLAG3_SOFTWARE)) {
			Logger::Log(ConvertString(std::format(L"Use Adapter:{}\n", adapterDesc.Description)));
			break;
		}

		useAdapter_ = nullptr;
	}

	assert(useAdapter_ != nullptr);

	D3D_FEATURE_LEVEL featureLevels[] = {
	D3D_FEATURE_LEVEL_12_2, D3D_FEATURE_LEVEL_12_1, D3D_FEATURE_LEVEL_12_0
	};

	const char* featureLevelStrings[] = { "12.2","12.1","12.0" };
	for (size_t i = 0; i < _countof(featureLevels); ++i) {
		hr = D3D12CreateDevice(useAdapter_.Get(), featureLevels[i], IID_PPV_ARGS(&device_));
		if (SUCCEEDED(hr)) {
			Logger::Log(std::format("FeatureLevel : {}\n", featureLevelStrings[i]));
			break;
		}
	}

	assert(device_ != nullptr);
	Logger::Log("Complete create D3D12Device!!!\n");


	//デバイスの作成が完了したのでディスクリプタサイズを取る
	srvDescriptorAllocator_.descriptorSize = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	rtvDescriptorAllocator_.descriptorSize = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	dsvDescriptorAllocator_.descriptorSize = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);

	//エラー駄目絶対
#ifdef _DEBUG
	Microsoft::WRL::ComPtr<ID3D12InfoQueue> infoQueue = nullptr;
	if (SUCCEEDED(device_->QueryInterface(IID_PPV_ARGS(&infoQueue)))) {
		//やばいエラーで止まる
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, true);
		//エラーで止まる
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, true);
		//警告で止まる
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, true);

		//抑制するメッセージのID
		D3D12_MESSAGE_ID denyIds[] = {
			//windows11でのDXGIデバッグレイヤーとDX12デバックレイヤーの相互作用バグによるエラーメッセージ
			D3D12_MESSAGE_ID_RESOURCE_BARRIER_MISMATCHING_COMMAND_LIST_TYPE
		};

		//抑制するレベル
		D3D12_MESSAGE_SEVERITY severities[] = { D3D12_MESSAGE_SEVERITY_INFO };
		D3D12_INFO_QUEUE_FILTER filter{};
		filter.DenyList.NumIDs = _countof(denyIds);
		filter.DenyList.pIDList = denyIds;
		filter.DenyList.NumSeverities = _countof(severities);
		filter.DenyList.pSeverityList = severities;
		//指定したメッセージの表示を抑制する
		infoQueue->PushStorageFilter(&filter);

	}
#endif // _DEBUG



}


/// <summary>
/// GPU作成
/// </summary>
void DirectXCommon::InitializeCommand() {

#pragma region 
	//コマンドキューを生成
	D3D12_COMMAND_QUEUE_DESC commandQueueDesc{};
	HRESULT hr = device_->CreateCommandQueue(&commandQueueDesc, IID_PPV_ARGS(&commandQueue_));
	//生成が上手くいかない場合起動できない
	assert(SUCCEEDED(hr));
	//コマンドロケーターを生成する
	hr = device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator_));
	assert(SUCCEEDED(hr));
	//コマンドリストを生成する
	hr = device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocator_.Get(), nullptr, IID_PPV_ARGS(&commandList_));
	assert(SUCCEEDED(hr));

	commandList_->Close();
#pragma endregion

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
	HRESULT hr = dxgiFactory_->CreateSwapChainForHwnd(commandQueue_.Get(), hwnd_, &swapChainDesc, nullptr, nullptr, reinterpret_cast<IDXGISwapChain1**>(swapChain_.GetAddressOf()));
	assert(SUCCEEDED(hr));
}


/// <summary>
/// ディスクリプタヒープの生成
/// </summary>
void DirectXCommon::InitializeDescriptorHeap() {
	rtvDescriptorAllocator_.heap = CreateDescriptorHeap(device_, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 2, false);

	//SRV用のヒープ。ディスクリプタの数は128
	srvDescriptorAllocator_.heap = CreateDescriptorHeap(device_, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 128, true);

	//DSV用のヒープ。ディスクリプタの数は1
	dsvDescriptorAllocator_.heap = CreateDescriptorHeap(device_, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1, false);
	rtvDescriptorAllocator_.currentIndex = 0;
	srvDescriptorAllocator_.currentIndex = 0;
	dsvDescriptorAllocator_.currentIndex = 0;

	//SwapChainからResourceを引っ張ってくる
	HRESULT hr = swapChain_->GetBuffer(0, IID_PPV_ARGS(&swapChainResources_[0]));
	assert(SUCCEEDED(hr));
	hr = swapChain_->GetBuffer(1, IID_PPV_ARGS(&swapChainResources_[1]));
	assert(SUCCEEDED(hr));

	//RTVの設定
	D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
	rtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;//出力結果をSRGBに変換して書きこむ
	rtvFormat_ = rtvDesc.Format;
	rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;//2dテクスチャとして書きこむ
	//ディスクリプタの開いてる場所を取得
	rtvHandle_[0] = GetCPUDescriptorHandle(rtvDescriptorAllocator_, rtvDescriptorAllocator_.Allocate());
	device_->CreateRenderTargetView(swapChainResources_[0].Get(), &rtvDesc, rtvHandle_[0]);

	//2つ目のディスクリプタハンドルを得て作る。
	rtvHandle_[1] = GetCPUDescriptorHandle(rtvDescriptorAllocator_, rtvDescriptorAllocator_.Allocate());
	device_->CreateRenderTargetView(swapChainResources_[1].Get(), &rtvDesc, rtvHandle_[1]);
}


void DirectXCommon::InitializeDepthStencilResource() {
	depthStencilResource_ = CreateDepthStencilTextureResource(device_, clientWidth_, clientHeight_);

	//DSVの設定
	D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
	dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	//DSVHeapの先頭にDSVをつくる
	dsvHandle_ = GetCPUDescriptorHandle(dsvDescriptorAllocator_, dsvDescriptorAllocator_.Allocate());
	device_->CreateDepthStencilView(depthStencilResource_.Get(), &dsvDesc, dsvHandle_);

}

/// <summary>
/// FenceとEventの生成
/// </summary>
void DirectXCommon::InitializeFence() {

	//初期値0でFenceをつくる
	HRESULT hr = device_->CreateFence(fenceValue_, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_));
	assert(SUCCEEDED(hr));

	//Fenceのsignalを待つためのイベントを作成する
	fenceEvent_ = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	assert(fenceEvent_ != nullptr);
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

void  DirectXCommon::InitializeViewport() {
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
// ディスクリプター系の関数
//==================================

/// <summary>
//ディスクリプターヒープの作成
/// </summary>
Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> DirectXCommon::CreateDescriptorHeap(const Microsoft::WRL::ComPtr<ID3D12Device>& device,
	D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible) {

	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptorHeap = nullptr;
	D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc{};
	descriptorHeapDesc.Type = heapType;//レンダービュー用
	descriptorHeapDesc.NumDescriptors = numDescriptors;//ダブルバッファ用に2つ。多くても問題ない
	descriptorHeapDesc.Flags = shaderVisible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	HRESULT  hr = device->CreateDescriptorHeap(&descriptorHeapDesc, IID_PPV_ARGS(&descriptorHeap));
	assert(SUCCEEDED(hr));
	return descriptorHeap;
}

//==================================
// デプスステンシルテクスチャリソースの作成関数
//==================================

Microsoft::WRL::ComPtr<ID3D12Resource> DirectXCommon::CreateDepthStencilTextureResource(const Microsoft::WRL::ComPtr<ID3D12Device>& device, int32_t width, int32_t height) {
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


//==================================
//GPUを待機する関数
//==================================

void DirectXCommon::WaitForGPU() {
	//Fenceの値を更新
	fenceValue_++;
	//GPUがここまでたどり着いたときに、Fenceの値を指定した値に代入するようにSignalを送る
	commandQueue_->Signal(fence_.Get(), fenceValue_);

	//Fenceの値が指定したシグナルの値にたどり着いているかを確認する
	if (fence_->GetCompletedValue() < fenceValue_) {
		//指定したSignalにたどり着いていないのでたどり着くまで待つようにイベントを設定する
		fence_->SetEventOnCompletion(fenceValue_, fenceEvent_);
		WaitForSingleObject(fenceEvent_, INFINITE);
	}
}
