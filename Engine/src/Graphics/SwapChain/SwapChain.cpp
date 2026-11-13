#include "SwapChain.h"
#include "Graphics/GraphicsDevice/GraphicsDevice.h"
#include <NemoEngine/Core/Logger/Logger.h>
#include <cassert>

namespace NemoEngine {

void SwapChain::Initialize(HWND hwnd, WindowSize windowSize, GraphicsDevice* graphicsDevice, bool vSync, uint32_t bufferCount) {
	assert(bufferCount >= 2);
	hwnd_ = hwnd;
	clientWidth_ = windowSize.width;
	clientHeight_ = windowSize.height;
	graphicsDevice_ = graphicsDevice;
	device_ = graphicsDevice->GetDevice();
	dxgiFactory_ = graphicsDevice->GetDXGIFactory();
	vSync_ = vSync;
	frames_.resize(bufferCount);
	InitializeSwapChain();
	InitializeFrameContext();
	InitializeDepthStencilResource();
	InitializeViewport();
	frameIndex_ = swapChain_->GetCurrentBackBufferIndex();
}

void SwapChain::Finalize() {
	for (FrameContext& frame : frames_) {
		frame.commandList.Reset();
		frame.commandAllocator.Reset();
		frame.backBuffer.Reset();
		frame = {};
	}

	frames_.clear();
	depthStencilResource_.Reset();
	dsvHandle_ = {};
	swapChain_.Reset();
	graphicsDevice_ = nullptr;
	device_ = nullptr;
	dxgiFactory_ = nullptr;
	hwnd_ = nullptr;
	frameIndex_ = 0;
	bufferCount_ = 0;
}

void SwapChain::BeginFrame() {
	frameIndex_ = swapChain_->GetCurrentBackBufferIndex();
	assert(frameIndex_ < frames_.size());
	FrameContext* frame = &frames_[frameIndex_];
	graphicsDevice_->WaitForGPU(frame->fenceValue);
	assert(frame->fenceValue <= graphicsDevice_->GetCompletedFence());
	HRESULT hr = frame->commandAllocator->Reset();
	assert(SUCCEEDED(hr));
	hr = frame->commandList->Reset(frame->commandAllocator.Get(), nullptr);
	assert(SUCCEEDED(hr));
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = frame->backBuffer.Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	frame->commandList->ResourceBarrier(1, &barrier);
	ID3D12DescriptorHeap* descriptorHeaps[] = { graphicsDevice_->GetSRVAllocator()->heap.Get() };
	frame->commandList->SetDescriptorHeaps(1, descriptorHeaps);
}

void SwapChain::EndFrame() {
	FrameContext* frame = &frames_[frameIndex_];
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = frame->backBuffer.Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	frame->commandList->ResourceBarrier(1, &barrier);
	HRESULT hr = frame->commandList->Close();
	assert(SUCCEEDED(hr));
	ID3D12CommandList* commandLists[] = { frame->commandList.Get() };
	graphicsDevice_->GetCommandQueue()->ExecuteCommandLists(1, commandLists);
	frame->fenceValue = graphicsDevice_->Signal();
	swapChain_->Present(vSync_ ? 1 : 0, 0);
}

void SwapChain::InitializeSwapChain() {
	DXGI_SWAP_CHAIN_DESC1 desc{};
	desc.Width = clientWidth_;
	desc.Height = clientHeight_;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	desc.BufferCount = static_cast<UINT>(frames_.size());
	bufferCount_ = desc.BufferCount;
	desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	HRESULT hr = dxgiFactory_->CreateSwapChainForHwnd(graphicsDevice_->GetCommandQueue(), hwnd_, &desc, nullptr, nullptr, reinterpret_cast<IDXGISwapChain1**>(swapChain_.GetAddressOf()));
	assert(SUCCEEDED(hr));
}

bool SwapChain::Resize(WindowSize size) {
	if (size.width <= 0 || size.height <= 0) {
		return false;
	}

	const auto width = static_cast<uint32_t>(size.width);
	const auto height = static_cast<uint32_t>(size.height);
	if (width == clientWidth_ && height == clientHeight_) {
		return true;
	}

	graphicsDevice_->Flush();
	for (auto& frame : frames_) {
		frame.backBuffer.Reset();
	}

	const HRESULT hr = swapChain_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
	if (FAILED(hr)) {
		Logger::Log(std::format("ResizeBuffers failed: {:#x}\n", static_cast<uint32_t>(hr)));
		return false;
	}

	clientWidth_ = width;
	clientHeight_ = height;
	for (auto& frame : frames_) {
		if (!UpdateBackBuffer(frame)) {
			return false;
		}
	}

	InitializeDepthStencilResource();
	InitializeViewport();
	frameIndex_ = swapChain_->GetCurrentBackBufferIndex();
	return IsReady();
}

bool SwapChain::UpdateBackBuffer(FrameContext& frame) {
	const HRESULT hr = swapChain_->GetBuffer(frame.index, IID_PPV_ARGS(&frame.backBuffer));
	if (FAILED(hr)) {
		Logger::Log(std::format("GetBuffer failed: {:#x}\n", static_cast<uint32_t>(hr)));
		return false;
	}

	D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
	rtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	device_->CreateRenderTargetView(frame.backBuffer.Get(), &rtvDesc, frame.rtvHandle);
	return true;
}

void SwapChain::InitializeFrameContext() {
	for (uint32_t i = 0; i < frames_.size(); ++i) {
		FrameContext& frame = frames_[i];
		frame.index = i;
		HRESULT hr = device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&frame.commandAllocator));
		assert(SUCCEEDED(hr));
		const uint32_t index = graphicsDevice_->GetRTVAllocator()->Allocate();
		if (index == DescriptorAllocator::kInvalidIndex) {
			return;
		}

		frame.rtvHandle = graphicsDevice_->GetRTVAllocator()->GetCPUDescriptorHandle(index);
		if (!UpdateBackBuffer(frame)) {
			return;
		}

		hr = device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, frame.commandAllocator.Get(), nullptr, IID_PPV_ARGS(&frame.commandList));
		assert(SUCCEEDED(hr));
		frame.commandList->Close();
		Logger::Log(std::format("Init Frame {} RTV {} BackBuffer {:p}\n", i, frame.rtvHandle.ptr, static_cast<void*>(frame.backBuffer.Get())));
	}
}

void SwapChain::InitializeDepthStencilResource() {
	depthStencilResource_ = CreateDepthStencilTextureResource(device_, clientWidth_, clientHeight_);
	if (!depthStencilResource_) {
		return;
	}

	D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
	dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	if (dsvHandle_.ptr == 0) {
		auto* allocator = graphicsDevice_->GetDSVAllocator();
		const uint32_t index = allocator->Allocate();
		if (index == DescriptorAllocator::kInvalidIndex) {
			return;
		}

		dsvHandle_ = allocator->GetCPUDescriptorHandle(index);
	}

	device_->CreateDepthStencilView(depthStencilResource_.Get(), &dsvDesc, dsvHandle_);
}

void SwapChain::InitializeViewport() {
	viewport_.Width = static_cast<float>(clientWidth_);
	viewport_.Height = static_cast<float>(clientHeight_);
	viewport_.MinDepth = 0.0f;
	viewport_.MaxDepth = 1.0f;
	scissorRect_.right = static_cast<LONG>(clientWidth_);
	scissorRect_.bottom = static_cast<LONG>(clientHeight_);
}

Microsoft::WRL::ComPtr<ID3D12Resource> SwapChain::CreateDepthStencilTextureResource(ID3D12Device* device, int32_t width, int32_t height) {
	D3D12_RESOURCE_DESC desc{};
	desc.Width = width;
	desc.Height = height;
	desc.MipLevels = 1;
	desc.DepthOrArraySize = 1;
	desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	desc.SampleDesc.Count = 1;
	desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
	D3D12_HEAP_PROPERTIES heap{};
	heap.Type = D3D12_HEAP_TYPE_DEFAULT;
	D3D12_CLEAR_VALUE clear{};
	clear.DepthStencil.Depth = 1.0f;
	clear.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	Microsoft::WRL::ComPtr<ID3D12Resource> resource;
	HRESULT hr = device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &clear, IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(hr));
	return resource;
}

} // namespace NemoEngine
