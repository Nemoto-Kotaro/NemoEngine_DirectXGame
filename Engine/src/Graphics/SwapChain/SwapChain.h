#pragma once
#include <Windows.h>
#include <vector>
#include <wrl.h>
#include <dxgi1_6.h>
#include "Graphics/Frame/FrameContext.h"
#include <NemoEngine/Core/EngineSetting/EngineSetting.h>

namespace NemoEngine {

class GraphicsDevice;

class SwapChain {
public:
	void Initialize(HWND hwnd, WindowSize windowSize, GraphicsDevice* graphicsDevice, bool vSync, uint32_t bufferCount);
	void Finalize();
	void BeginFrame();
	void EndFrame();
	bool Resize(WindowSize size);
	bool IsReady() const {
		if (!swapChain_ || !depthStencilResource_ || dsvHandle_.ptr == 0) {
			return false;
		}

		for (const auto& frame : frames_) {
			if (!frame.backBuffer || !frame.commandList || frame.rtvHandle.ptr == 0) {
				return false;
			}
		}

		return !frames_.empty();
	}

	ID3D12GraphicsCommandList* GetFrameCommandList() const { return frames_[frameIndex_].commandList.Get(); }
	FrameContext* GetCurrentFrame() { return &frames_[frameIndex_]; }
	uint32_t GetBufferCount() const { return bufferCount_; }
	D3D12_VIEWPORT* GetViewport() { return &viewport_; }
	D3D12_RECT* GetScissorRect() { return &scissorRect_; }
	D3D12_CPU_DESCRIPTOR_HANDLE* GetDSVHandle() { return &dsvHandle_; }

private:
	void InitializeSwapChain();
	void InitializeFrameContext();
	bool UpdateBackBuffer(FrameContext& frame);
	void InitializeDepthStencilResource();
	void InitializeViewport();
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(ID3D12Device* device, int32_t width, int32_t height);

	GraphicsDevice* graphicsDevice_ = nullptr;
	ID3D12Device* device_ = nullptr;
	IDXGIFactory7* dxgiFactory_ = nullptr;
	HWND hwnd_ = nullptr;
	Microsoft::WRL::ComPtr<IDXGISwapChain4> swapChain_;
	std::vector<FrameContext> frames_;
	uint32_t frameIndex_ = 0;
	uint32_t bufferCount_ = 0;
	uint32_t clientWidth_ = 0;
	uint32_t clientHeight_ = 0;
	bool vSync_ = true;
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_{};
	Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;
	D3D12_VIEWPORT viewport_{};
	D3D12_RECT scissorRect_{};
};

} // namespace NemoEngine
