#pragma once
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

#include "Engine/Assets/Texture/Texture.h"

class Renderer;

class TextureManager  {
	friend class Renderer;
public:
	void Initialize(ID3D12DescriptorHeap* srvHeap, uint32_t srvSize);

	Texture Load(const std::string& filePath);
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(const Texture& texture) const;

private:
	ID3D12DescriptorHeap* srvHeap_ = nullptr;
	uint32_t srvSize_;
	uint32_t useSRVIndex_ = 0;

	uint32_t nextSrvIndex_ = 1;

	std::unordered_map<std::string, uint32_t> lookup_;
	std::vector<std::unique_ptr<TextureResource>> textures_;
};
