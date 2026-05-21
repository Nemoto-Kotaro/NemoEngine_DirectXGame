#pragma once
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

#include "Engine/Assets/Texture/Texture.h"
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"

class Renderer;

class TextureManager  {
	friend class Renderer;
public:
	void Initialize(DescriptorAllocator& descriptorAllocator);

	Texture Load(const std::string& filePath);
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(const Texture& texture) const;

private:
	DescriptorAllocator& srvDescriptorAllocator_;

	std::unordered_map<std::string, uint32_t> lookup_;
	std::vector<std::unique_ptr<TextureResource>> textures_;
};
