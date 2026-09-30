#pragma once
#include <cstdint>
#include <d3d12.h>
#include <wrl.h>

namespace NemoEngine {

struct FrameContext {
	uint32_t index = 0;
	Microsoft::WRL::ComPtr<ID3D12Resource> backBuffer;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator;
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList;
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle{};
	uint64_t fenceValue = 0;
};

} // namespace NemoEngine
