#include "GraphicsDevice.h"
#include <NemoEngine/Core/Logger/Logger.h>
#include <cassert>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dxcompiler.lib")
#pragma comment(lib, "dxguid.lib")


//==================================
// 初期化
//==================================

namespace NemoEngine {

void GraphicsDevice::Initialize() {
	Logger::Log("GraphicsDevice::SceneInitialize START\n");
	InitializeDevice();
	InitializeFence();
	Logger::Log("GraphicsDevice::SceneInitialize END\n");
}

void GraphicsDevice::Finalize() {
	CloseHandle(fenceEvent_);
}

//==================================
// デバイスの初期化
//==================================


void GraphicsDevice::InitializeDevice() {

	//===========Factory===========

	HRESULT hr = CreateDXGIFactory(IID_PPV_ARGS(&dxgiFactory_));
	//関数の成功をSUCCEEDEDマクロで判定
	assert(SUCCEEDED(hr));
	Logger::Log(std::format("DXGIFactory created {:p}\n", static_cast<void*>(dxgiFactory_.Get())));

	//===========アダプタ選択===========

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
	Logger::Log(std::format("Adapter selected: {:p}\n", static_cast<void*>(useAdapter_.Get())));

	//===========Device生成===========

	Logger::Log(std::format("D3D12 Device created {:p}\n", static_cast<void*>(device_.Get())));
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


	//===========エラーの設定===========

	//エラー駄目絶対
#ifdef _DEBUG
	if (SUCCEEDED(device_->QueryInterface(IID_PPV_ARGS(&infoQueue_)))) {
		//やばいエラーで止まる
		infoQueue_->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, true);
		//エラーで止まる
		infoQueue_->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, true);
		//警告で止まる
		infoQueue_->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, true);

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
		infoQueue_->PushStorageFilter(&filter);

	}
#endif // _DEBUG
	Logger::Log("Create Descriptor Heaps START\n");

	rtvDescriptorAllocator_.heap = CreateDescriptorHeap(device_, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 128, false);
	rtvDescriptorAllocator_.currentIndex = 0;
	rtvDescriptorAllocator_.descriptorSize = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	Logger::Log(std::format("RTV Heap created size=2 {:p}\n", static_cast<void*>(rtvDescriptorAllocator_.heap.Get())));

	//SRV用のヒープ。ディスクリプタの数は128
	srvDescriptorAllocator_.heap = CreateDescriptorHeap(device_, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 128, true);
	srvDescriptorAllocator_.currentIndex = 0;
	srvDescriptorAllocator_.descriptorSize = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	Logger::Log(std::format("SRV Heap created size=128 {:p}\n", static_cast<void*>(srvDescriptorAllocator_.heap.Get())));

	//DSV用のヒープ。ディスクリプタの数は128
	dsvDescriptorAllocator_.heap = CreateDescriptorHeap(device_, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 128, false);
	dsvDescriptorAllocator_.currentIndex = 0;
	dsvDescriptorAllocator_.descriptorSize = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
	Logger::Log(std::format("DSV Heap created size=1 {:p}\n", static_cast<void*>(dsvDescriptorAllocator_.heap.Get())));

	Logger::Log("Descriptor Heaps INITIALIZED\n");
}


//==================================
//Fence初期化
//==================================

void GraphicsDevice::InitializeFence() {
	Logger::Log("InitializeFence START\n");

	//初期値0でFenceをつくる
	HRESULT hr = device_->CreateFence(fenceValue_, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_));
	assert(SUCCEEDED(hr));

	Logger::Log(std::format("Fence created {:p}\n", static_cast<void*>(fence_.Get())));

	//Fenceのsignalを待つためのイベントを作成する
	fenceEvent_ = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	assert(fenceEvent_ != nullptr);

	Logger::Log(std::format("CommandQueue created {:p}\n", static_cast<void*>(commandQueue_.Get())));

	//コマンドキューを生成
	D3D12_COMMAND_QUEUE_DESC commandQueueDesc{};
	hr = device_->CreateCommandQueue(&commandQueueDesc, IID_PPV_ARGS(&commandQueue_));
	assert(SUCCEEDED(hr));

	Logger::Log("InitializeFence COMPLETE\n");
}


//==================================
//GPUの同期
//==================================

void GraphicsDevice::Submit(ID3D12CommandList* list) {
	commandQueue_->ExecuteCommandLists(1, &list);
}


uint64_t GraphicsDevice::Signal() {
	fenceValue_++;

	HRESULT hr = commandQueue_->Signal(fence_.Get(), fenceValue_);
	assert(SUCCEEDED(hr));

	return fenceValue_;
}


void GraphicsDevice::Flush() {
	Logger::Log(std::format("Flush Start FenceValue {}\n", fenceValue_));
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

	Logger::Log("Flush COMPLETE (GPU synced)\n");
}

void GraphicsDevice::WaitForGPU(uint64_t fenceValue) {

	// すでにそのフレームまでGPUが進んでるなら待たない
	if (fence_->GetCompletedValue() >= fenceValue) {
		return;
	}

	// 未完了ならイベント待機
	HRESULT hr = fence_->SetEventOnCompletion(fenceValue, fenceEvent_);
	assert(SUCCEEDED(hr));

	WaitForSingleObject(fenceEvent_, INFINITE);

}

//==================================
// ディスクリプターの生成関数
//==================================

Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> GraphicsDevice::CreateDescriptorHeap(const Microsoft::WRL::ComPtr<ID3D12Device>& device,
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

//=================================
//リソース生成
//=================================

Microsoft::WRL::ComPtr<ID3D12Resource> GraphicsDevice::CreateBufferResource(size_t sizeInBytes) {
	D3D12_HEAP_PROPERTIES uploadHeapProperties{};
	uploadHeapProperties.Type = D3D12_HEAP_TYPE_UPLOAD; //UploadHeapを使う
	//頂点リソースの設定
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	resourceDesc.Width = sizeInBytes;
	//バッファの場合はこれらを1にする決まり
	resourceDesc.Height = 1;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.SampleDesc.Count = 1;
	//バッファの場合はこれをする決まり
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	Microsoft::WRL::ComPtr<ID3D12Resource> resource = nullptr;
	HRESULT hr = device_->CreateCommittedResource(&uploadHeapProperties, D3D12_HEAP_FLAG_NONE,
		&resourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(hr));

	Logger::Log(std::format("CreateBufferResource size={}\n", sizeInBytes));

	return resource;
}


Microsoft::WRL::ComPtr<ID3D12Resource> GraphicsDevice::CreateTextureResource(const DirectX::TexMetadata& metadata) {
	//metadataを基にResourceの設定
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Width = UINT(metadata.width);
	resourceDesc.Height = UINT(metadata.height);
	resourceDesc.MipLevels = UINT16(metadata.mipLevels);//mipmapの数
	resourceDesc.DepthOrArraySize = UINT(metadata.arraySize);//奥行or配列textureの配列数
	resourceDesc.Format = metadata.format;
	resourceDesc.SampleDesc.Count = 1;//サンプリングカウント1固定
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION(metadata.dimension);//テクスチャの次元数

	//利用するHeapの設定。特殊な運用
	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;//VRAM上に作成

	//リソースの生成
	Microsoft::WRL::ComPtr<ID3D12Resource> resource = nullptr;
	HRESULT hr = device_->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_COPY_DEST,//データ転送される設定
		nullptr,
		IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(hr));
	Logger::Log(std::format("CreateTextureResource {:d}x{:d}\n",metadata.width, metadata.height));

	return resource;
}

void  GraphicsDevice::CreateShaderResourceView(ID3D12Resource* pResource, const D3D12_SHADER_RESOURCE_VIEW_DESC* srvDesc, D3D12_CPU_DESCRIPTOR_HANDLE textureSrvHandleCPU) {
	device_->CreateShaderResourceView(pResource, srvDesc, textureSrvHandleCPU);
}



//ディスクリプターハンドルの取得CPU
D3D12_CPU_DESCRIPTOR_HANDLE DescriptorAllocator::GetCPUDescriptorHandle(uint32_t index) {
	if (!heap || index >= heap->GetDesc().NumDescriptors) {
		Logger::Log("CPU descriptor index is outside the heap\n");
		return {};
	}
	D3D12_CPU_DESCRIPTOR_HANDLE handleCPU = heap->GetCPUDescriptorHandleForHeapStart();
	handleCPU.ptr += (descriptorSize * index);
	return handleCPU;
}

//ディスクリプターハンドルの取得GPU
D3D12_GPU_DESCRIPTOR_HANDLE DescriptorAllocator::GetGPUDescriptorHandle(uint32_t index) {
	if (!heap || index >= heap->GetDesc().NumDescriptors) {
		Logger::Log("GPU descriptor index is outside the heap\n");
		return {};
	}
	D3D12_GPU_DESCRIPTOR_HANDLE handleGPU = heap->GetGPUDescriptorHandleForHeapStart();
	handleGPU.ptr += (descriptorSize * index);
	return handleGPU;
}



} // namespace NemoEngine
