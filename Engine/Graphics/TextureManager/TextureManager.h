#pragma once
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

#include "Engine/Assets/Texture/Texture.h"
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"


class TextureManager {
public:
	void Initialize(DescriptorAllocator* descriptorAllocator, GraphicsDevice* graphicsDevice, GraphicsCommandContext ctx);

	Texture Load(const std::string& filePath);
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(const Texture& texture) const;

private:

	Microsoft::WRL::ComPtr<ID3D12Resource> UploadTextureData(const Microsoft::WRL::ComPtr<ID3D12Resource>& texture, const DirectX::ScratchImage& mipImages);

	DescriptorAllocator* srvDescriptorAllocator_ = nullptr;
	GraphicsDevice* graphicsDevice_;
	GraphicsCommandContext ctx_;

	std::unordered_map<std::string, uint32_t> lookup_;
	std::vector<std::unique_ptr<TextureResource>> textures_;
};
