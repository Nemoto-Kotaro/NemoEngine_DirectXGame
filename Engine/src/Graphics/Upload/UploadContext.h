#pragma once
#include <wrl.h>
#include <d3d12.h>

namespace NemoEngine {

class GraphicsDevice;

class UploadContext {
public:
	void Initialize(GraphicsDevice* graphicsDevice);
	void Finalize();

	ID3D12GraphicsCommandList* GetCommandList() const { return commandList_.Get(); }
	ID3D12CommandAllocator* GetCommandAllocator() const { return commandAllocator_.Get(); }

private:
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator_;
};

} // namespace NemoEngine
