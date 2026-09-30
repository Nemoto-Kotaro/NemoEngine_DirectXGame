#pragma once
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
namespace DirectX {
	class ScratchImage;
}

struct ID3D12GraphicsCommandList;
struct ID3D12CommandAllocator;

namespace NemoEngine {

class DescriptorAllocator;
class GraphicsDevice;
class UploadContext;

class TextureResource {
public:
	ID3D12Resource* GetResource() const { return resource_.Get(); };
private:
	friend class TextureManager;
	Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
};


class TextureManager {
public:
	void Initialize(GraphicsDevice* graphicsDevice, UploadContext* uploadContext);
	void Finalize();

	Texture Load(const std::string& filePath);

	Texture GetWhite1x1Texture() { return whiteTexture_; };
private:

	Microsoft::WRL::ComPtr<ID3D12Resource> UploadTextureData(const Microsoft::WRL::ComPtr<ID3D12Resource>& texture, const DirectX::ScratchImage& mipImages);

	DescriptorAllocator* srvDescriptorAllocator_ = nullptr;
	GraphicsDevice* graphicsDevice_ = nullptr;

	ID3D12GraphicsCommandList* commandList_ = nullptr;
	ID3D12CommandAllocator* commandAllocator_ = nullptr;

	std::unordered_map<std::string, D3D12_GPU_DESCRIPTOR_HANDLE> lookup_;
	std::vector<std::unique_ptr<TextureResource>> textures_;
	Texture whiteTexture_;
};


} // namespace NemoEngine
