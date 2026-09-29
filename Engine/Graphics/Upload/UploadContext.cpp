#include "UploadContext.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include <cassert>

namespace NemoEngine {

void UploadContext::Initialize(GraphicsDevice* graphicsDevice) {
	ID3D12Device* device = graphicsDevice->GetDevice();
	HRESULT hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator_));
	assert(SUCCEEDED(hr));
	hr = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocator_.Get(), nullptr, IID_PPV_ARGS(&commandList_));
	assert(SUCCEEDED(hr));
	commandList_->Close();
}

void UploadContext::Finalize() {
	commandList_.Reset();
	commandAllocator_.Reset();
}

} // namespace NemoEngine
