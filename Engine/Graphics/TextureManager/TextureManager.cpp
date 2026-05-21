#include "TextureManager.h"

#include <cassert>
#include <memory>
#include "externals/DirectXTex/DirectXTex.h"
#include "externals/DirectXTex/d3dx12.h"

#include "Engine/Logger/Logger.h"
#include "Engine/Engine.h"
#include "Engine/Graphics/Renderer/Renderer.h"
#include "Engine/Utility/StringUtility/StringUtility.h"


//==========プロトタイプ宣言==========


//テクスチャリソースにデータを転送
DirectX::ScratchImage LoadTexture(const std::string& filePath);


//==========シングルトン==========


//==========リソース作成==========

void TextureManager::Initialize(DescriptorAllocator& descriptorAllocator) {
	srvDescriptorAllocator_ = descriptorAllocator;
}


Texture TextureManager::Load(const std::string& filePath) {

	Renderer* renderer = OriginalEngine::GetRenderer();

	if (lookup_.contains(filePath)) {
		return Texture{ lookup_[filePath] };
	}

	DirectX::ScratchImage mipImages = LoadTexture(filePath);
	const DirectX::TexMetadata& metadata = mipImages.GetMetadata();
	Microsoft::WRL::ComPtr<ID3D12Resource> textureResource = renderer->CreateTextureResource(metadata);
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource = renderer->UploadTextureData(textureResource, mipImages);


	//metadataをもとにSRVの設定
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = metadata.format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = UINT(metadata.mipLevels);

	uint32_t srvIndex = srvDescriptorAllocator_.Allocate();

	//SRVを作成するディスクリプタヒープの場所を決める
	D3D12_CPU_DESCRIPTOR_HANDLE textureSrvHandleCPU = GetCPUDescriptorHandle(srvDescriptorAllocator_, srvIndex);
	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU = GetGPUDescriptorHandle(srvDescriptorAllocator_, srvIndex);
	//srvの生成
	renderer->CreateShaderResourceView(textureResource.Get(), &srvDesc, textureSrvHandleCPU);

	std::unique_ptr<TextureResource> texture = std::make_unique<TextureResource>();
	texture->resource_ = textureResource;
	texture->srvIndex_ = srvIndex;


	textures_.push_back(std::move(texture));
	uint32_t id = (uint32_t)textures_.size();

	lookup_[filePath] = id;

	return Texture{ id };
}

//==========idからGPUを持ってくる==========

D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetGPUHandle(const Texture& texture) const {

	assert(texture.id != UINT32_MAX);

	const TextureResource* textureResource =
		textures_[texture.id - 1].get();

	return GetGPUDescriptorHandle(srvDescriptorAllocator_, textureResource->GetSrvIndex());
}


//==========テクスチャ==========


//----テクスチャデータを読む----
DirectX::ScratchImage LoadTexture(const std::string& filePath) {
	//テクスチャファイルを読み込んでプログラムで扱えるようにする
	DirectX::ScratchImage image{};
	std::wstring filePathW = ConvertString(filePath);
	HRESULT hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_FORCE_SRGB, nullptr, image);
	assert(SUCCEEDED(hr));

	//ミップマップの作成
	DirectX::ScratchImage mipImages{};
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_SRGB, 0, mipImages);
	assert(SUCCEEDED(hr));

	return mipImages;
}

