#include "TextureLoader.h"

#include <cassert>
#include <memory>
#include "externals/DirectXTex/DirectXTex.h"
#include "externals/DirectXTex/d3dx12.h"

#include <NemoEngine/Core/Logger/Logger.h>
#include <NemoEngine/Core/Utility/StringUtility/StringUtility.h>
#include "Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Graphics/Upload/UploadContext.h"


//==========プロトタイプ宣言==========


//テクスチャリソースにデータを転送
namespace NemoEngine {

DirectX::ScratchImage LoadTexture(const std::string& filePath);


//==========リソース作成==========

void TextureManager::Initialize(GraphicsDevice* graphicsDevice, UploadContext* uploadContext) {
	Logger::Log("TextureManager::SceneInitialize START\n");
	graphicsDevice_ = graphicsDevice;
	srvDescriptorAllocator_ = graphicsDevice->GetSRVAllocator();
	commandList_ = uploadContext->GetCommandList();
	commandAllocator_ = uploadContext->GetCommandAllocator();
	Logger::Log("TextureManager::SceneInitialize END\n");
	whiteTexture_ = Load("Resources/Textures/white1x1.png");
	Logger::Log("Load:white1x1.png\n");
}

void TextureManager::Finalize() {
	textures_.clear();
	lookup_.clear();
	whiteTexture_ = {};
	srvDescriptorAllocator_ = nullptr;
	graphicsDevice_ = nullptr;
	commandList_ = nullptr;
	commandAllocator_ = nullptr;
}


Texture TextureManager::Load(const std::string& filePath) {
	Logger::Log(std::format("Texture::Load begin {}\n", filePath));

	const auto it = lookup_.find(filePath);

	if (it != lookup_.end()) {
		Logger::Log(std::format("Texture::Cache hit {}\n", filePath));

		return it->second;
	}

	DirectX::ScratchImage mipImages = LoadTexture(filePath);
	if (mipImages.GetImageCount() == 0) {
		Logger::Log("Texture decode failed: " + filePath + "\n");
		return {};
	}

	const DirectX::TexMetadata& metadata = mipImages.GetMetadata();
	Microsoft::WRL::ComPtr<ID3D12Resource> textureResource = graphicsDevice_->CreateTextureResource(metadata);
	Logger::Log(std::format("Texture::Upload begin size={}\n", mipImages.GetMetadata().width));
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource = UploadTextureData(textureResource, mipImages);


	//metadataをもとにSRVの設定
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = metadata.format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = UINT(metadata.mipLevels);

	uint32_t srvIndex = srvDescriptorAllocator_->Allocate();
	if (srvIndex == DescriptorAllocator::kInvalidIndex) {
		return whiteTexture_;
	}

	//SRVを作成するディスクリプタヒープの場所を決める
	D3D12_CPU_DESCRIPTOR_HANDLE textureSrvHandleCPU = srvDescriptorAllocator_->GetCPUDescriptorHandle(srvIndex);
	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU = srvDescriptorAllocator_->GetGPUDescriptorHandle(srvIndex);
	//srvの生成
	graphicsDevice_->CreateShaderResourceView(textureResource.Get(), &srvDesc, textureSrvHandleCPU);

	std::unique_ptr<TextureResource> texture = std::make_unique<TextureResource>();
	texture->resource_ = textureResource;


	textures_.push_back(std::move(texture));

	Texture textureHandle;
	textureHandle.handle = textureSrvHandleGPU;
	textureHandle.metadata = {
		static_cast<uint32_t>(metadata.width),
		static_cast<uint32_t>(metadata.height),
		static_cast<uint32_t>(metadata.mipLevels)
	};
	lookup_.emplace(filePath, textureHandle);

	Logger::Log(std::format("Texture::Registered id={:#x} path={}\n", static_cast<uint64_t>(textureSrvHandleGPU.ptr), filePath));

	return textureHandle;
}



//==========テクスチャ==========


//----テクスチャデータを読む----
DirectX::ScratchImage LoadTexture(const std::string& filePath) {
	//テクスチャファイルを読み込んでプログラムで扱えるようにする
	DirectX::ScratchImage image{};
	std::wstring filePathW = ConvertString(filePath);
	HRESULT hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_DEFAULT_SRGB, nullptr, image);
	if (FAILED(hr)) {
		return {};
	}

	if (image.GetMetadata().width <= 1 || image.GetMetadata().height <= 1) {
		return image; // mip作らない
	}

	//ミップマップの作成
	DirectX::ScratchImage mipImages{};
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_SRGB, 0, mipImages);
	if (FAILED(hr)) {
		return image;
	}

	return mipImages;
}



[[nodiscard]]
Microsoft::WRL::ComPtr<ID3D12Resource> TextureManager::UploadTextureData(const Microsoft::WRL::ComPtr<ID3D12Resource>& texture, const DirectX::ScratchImage& mipImages) {
	Logger::Log(std::format("Texture::Upload begin size={}\n", mipImages.GetMetadata().width));

	HRESULT hr = commandAllocator_->Reset();
	assert(SUCCEEDED(hr));
	hr = commandList_->Reset(commandAllocator_, nullptr);
	assert(SUCCEEDED(hr));

	std::vector<D3D12_SUBRESOURCE_DATA> subResources;
	DirectX::PrepareUpload(graphicsDevice_->GetDevice(), mipImages.GetImages(), mipImages.GetImageCount(), mipImages.GetMetadata(), subResources);
	uint64_t intermediateSize = GetRequiredIntermediateSize(texture.Get(), 0, UINT(subResources.size()));
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource = graphicsDevice_->CreateBufferResource(intermediateSize);
	UpdateSubresources(commandList_, texture.Get(), intermediateResource.Get(), 0, 0, UINT(subResources.size()), subResources.data());

	//Textureへの転送後は利用できるようにStateはCOPY_DESTからGENERIC_READに変更する
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = texture.Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;
	commandList_->ResourceBarrier(1, &barrier);

	//closeしてキック
	commandList_->Close();


	ID3D12CommandList* commandLists[] = { commandList_ };
	graphicsDevice_->Submit(*commandLists);
	graphicsDevice_->Flush();

	Logger::Log("Texture::Upload done\n");

	return intermediateResource;
}

} // namespace NemoEngine
