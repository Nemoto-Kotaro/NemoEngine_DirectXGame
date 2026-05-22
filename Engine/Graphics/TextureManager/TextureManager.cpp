#include "TextureManager.h"

#include <cassert>
#include <memory>
#include "externals/DirectXTex/DirectXTex.h"
#include "externals/DirectXTex/d3dx12.h"

#include "Engine/Logger/Logger.h"
#include "Engine/Engine.h"
#include "Engine/Utility/StringUtility/StringUtility.h"


//==========プロトタイプ宣言==========


//テクスチャリソースにデータを転送
DirectX::ScratchImage LoadTexture(const std::string& filePath);


//==========シングルトン==========


//==========リソース作成==========

void TextureManager::Initialize(GraphicsDevice* graphicsDevice,GraphicsCommandContext uploadCtx) {
	graphicsDevice_ = graphicsDevice;
	srvDescriptorAllocator_ = graphicsDevice->GetSRVAllocator();
	ctx_ = uploadCtx;
}


Texture TextureManager::Load(const std::string& filePath) {

	GraphicsDevice* garphicsDevice = OriginalEngine::GetGraphicsDevice();

	if (lookup_.contains(filePath)) {
		return Texture{ lookup_[filePath] };
	}

	DirectX::ScratchImage mipImages = LoadTexture(filePath);
	const DirectX::TexMetadata& metadata = mipImages.GetMetadata();
	Microsoft::WRL::ComPtr<ID3D12Resource> textureResource = graphicsDevice_->CreateTextureResource(metadata);
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource = UploadTextureData(textureResource, mipImages);


	//metadataをもとにSRVの設定
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = metadata.format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = UINT(metadata.mipLevels);

	uint32_t srvIndex = srvDescriptorAllocator_->Allocate();

	//SRVを作成するディスクリプタヒープの場所を決める
	D3D12_CPU_DESCRIPTOR_HANDLE textureSrvHandleCPU = GetCPUDescriptorHandle(srvDescriptorAllocator_, srvIndex);
	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU = GetGPUDescriptorHandle(srvDescriptorAllocator_, srvIndex);
	//srvの生成
	garphicsDevice->CreateShaderResourceView(textureResource.Get(), &srvDesc, textureSrvHandleCPU);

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



[[nodiscard]]
Microsoft::WRL::ComPtr<ID3D12Resource> TextureManager::UploadTextureData(const Microsoft::WRL::ComPtr<ID3D12Resource>& texture, const DirectX::ScratchImage& mipImages){


	Logger::Log(std::format("Upload CommandList {:p}\n",static_cast<void*>(ctx_.commandList)));

	HRESULT hr = ctx_.commandAllocator->Reset();
	assert(SUCCEEDED(hr));
	hr = ctx_.commandList->Reset(ctx_.commandAllocator, nullptr);
	assert(SUCCEEDED(hr));
	Logger::Log(std::format("Upload Reset {:p}\n", static_cast<void*>(ctx_.commandList)));

	std::vector<D3D12_SUBRESOURCE_DATA> subResources;
	DirectX::PrepareUpload(graphicsDevice_->GetDevice(), mipImages.GetImages(), mipImages.GetImageCount(), mipImages.GetMetadata(), subResources);
	uint64_t intermediateSize = GetRequiredIntermediateSize(texture.Get(), 0, UINT(subResources.size()));
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource = graphicsDevice_->CreateBufferResource(intermediateSize);
	UpdateSubresources(ctx_.commandList, texture.Get(), intermediateResource.Get(), 0, 0, UINT(subResources.size()), subResources.data());

	//Textureへの転送後は利用できるようにStateはCOPY_DESTからGENERIC_READに変更する
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = texture.Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;
	ctx_.commandList->ResourceBarrier(1, &barrier);

	//closeしてキック
	ctx_.commandList->Close();

	Logger::Log(std::format("Upload Close {:p}\n", static_cast<void*>(ctx_.commandList)));

	ID3D12CommandList* commandLists[] = { ctx_.commandList };
	graphicsDevice_->Submit(*commandLists);
	graphicsDevice_->Flush();

	return intermediateResource;
}