#include "Renderer.h"
#include <d3d12.h>
#include <cassert>
#include "externals/DirectXTex/d3dx12.h"

#include "Engine/Debug/DebugUtility/DebugUtility.h"
#include "Engine/Math/Math.h"

//=================================
//初期化
//=================================

void Renderer::Initialize(ID3D12Device* device, GraphicsCommandContext& commandCtx, const ShaderCompilerContext& ctx, TextureManager* textureManager) {
	pso_[PSOTypeObject3D].Initialize(device, ctx);
	device_ = device;
	commandCtx_ = &commandCtx;
	textureManager_ = textureManager;


	//WVP用のリソースをつくる
	for (uint32_t i = 0; i < kFrameCount; i++) {
		// kFrameCount個分のWVP行列のサイズを まとめて1つのバッファとして生成する
		wvpResource_[i] = CreateBufferResource(sizeof(TransformationMatrix) * kMaxDrawCount);
		wvpResource_[i]->Map(0, nullptr, reinterpret_cast<void**>(&wvpData_[i]));
	}
}


//=================================
//実行処理
//=================================

void  Renderer::BeginFrame() {
	renderViewQueue_.clear();
	activeCameras_.clear();
	currentDrawIndex_ = 0;
}


void Renderer::Flush(uint32_t frameIndex) {
	renderDirectionalLight_->UpdateGPUData();
	commandCtx_->commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	for (const RenderView& view : renderViewQueue_) {
		//カメラを更新
		view.camera->UpdateMatrix();

		for (uint32_t i = 0; i < PSOTypeCount; i++) {
			assert(i != PSOTypeCount);
			//PSOをセット
			commandCtx_->commandList->SetGraphicsRootSignature(pso_[i].GetRootSignature());
			commandCtx_->commandList->SetPipelineState(pso_[i].GetObjectPSO());



			//セット中のPSOと一致してるなら
			for (const RenderModelItem& modelItem : view.renderModelQueue_) {
				if (modelItem.psoType == i) {
					uint32_t idx = modelItem.wvpBufferIndex;
					TransformationMatrix* wvp = &wvpData_[frameIndex][idx];

					wvp->World = modelItem.world;
					wvp->WVP = MatrixMath::Multiply(modelItem.world, view.camera->GetViewProjection3DMatrix());

					D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = wvpResource_[frameIndex]->GetGPUVirtualAddress();
					cbvAddress += idx * sizeof(TransformationMatrix);
					assert(sizeof(TransformationMatrix) == 256);
					commandCtx_->commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kTransform), cbvAddress);
					commandCtx_->commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kLight), renderDirectionalLight_->directionalLightResource_->GetGPUVirtualAddress());

					Draw(*modelItem.model);
				}
			}

			for (const RenderSpriteItem& spriteItem : view.renderSpriteQueue_) {
				if (spriteItem.psoType == i) {
					uint32_t idx = spriteItem.wvpBufferIndex;
					TransformationMatrix* wvp = &wvpData_[frameIndex][idx];

					wvp->World = spriteItem.world;
					wvp->WVP = MatrixMath::Multiply(spriteItem.world, view.camera->GetViewProjection2DMatrix());

					D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = wvpResource_[frameIndex]->GetGPUVirtualAddress();
					cbvAddress += idx * sizeof(TransformationMatrix);
					assert(sizeof(TransformationMatrix) == 256);
					commandCtx_->commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kTransform), cbvAddress);
					commandCtx_->commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kLight), renderDirectionalLight_->directionalLightResource_->GetGPUVirtualAddress());
					
					Draw(*spriteItem.sprite);
				}
			}
		}
	}
}



void Renderer::SetPSOType(PSOType psoType) {
	psoType_ = psoType;
}

//=================================
//カメラ
//=================================


void Renderer::BeginCamera(Camera& camera) {
	//引数cameraを検索
	std::vector<Camera*>::iterator it = std::find(activeCameras_.begin(), activeCameras_.end(), &camera);

	//なかったら追加
	if (it == activeCameras_.end()) {
		activeCameras_.push_back(&camera);
	}

	//レンダービューを検索
	RenderView* view = FindView(&camera);

	//なかったら追加
	if (view == nullptr) {
		RenderView newView;
		newView.camera = &camera;
		renderViewQueue_.push_back(newView);
	}
}

void Renderer::EndCamera(Camera& camera) {
	//引数cameraを検索
	std::vector<Camera*>::iterator it = std::find(activeCameras_.begin(), activeCameras_.end(), &camera);

	//見つかったなら消す
	if (it != activeCameras_.end()) {
		activeCameras_.erase(it);
	}
}


//=================================
//ライト
//=================================

void Renderer::SetLight(DirectionalLight& light) {
	renderDirectionalLight_ = &light;
}

//=================================
//モデル
//=================================


void Renderer::Submit(Model& model, const Transform& transform) {
	Matrix4x4 world = MakeAffineMatrix(transform);
	RenderModelItem modelItem;
	modelItem.model = &model;
	modelItem.psoType = psoType_;
	modelItem.world = world;

	for (Camera* camera : activeCameras_) {

		RenderView* view = FindView(camera);
		assert(view != nullptr);
		modelItem.wvpBufferIndex = currentDrawIndex_;
		currentDrawIndex_++;

		view->renderModelQueue_.push_back(modelItem);
	}
}

void Renderer::Draw(const Model& model) {
	//形状を設定,三角形
	commandCtx_->commandList->IASetVertexBuffers(0, 1, &model.vertexBufferView_);
	commandCtx_->commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kMaterial), model.materialResource_->GetGPUVirtualAddress());
	commandCtx_->commandList->SetGraphicsRootDescriptorTable(uint32_t(RootSlot::kTexture), textureManager_->GetGPUHandle(model.texture_));
	assert(UINT(model.modelData_.vertices.size()) != 0);
	//描画
	commandCtx_->commandList->DrawInstanced(UINT(model.modelData_.vertices.size()), 1, 0, 0);
}



//=================================
//スプライト
//=================================

void Renderer::Submit(Sprite& sprite, const Transform2D& transform) {
	Matrix4x4 world= Make2DAffineMatrix(transform);
	RenderSpriteItem spriteItem;
	spriteItem.sprite = &sprite;
	spriteItem.psoType = psoType_;
	spriteItem.world = world;

	for (Camera* camera : activeCameras_) {

		RenderView* view = FindView(camera);
		assert(view != nullptr);
		spriteItem.wvpBufferIndex = currentDrawIndex_;
		currentDrawIndex_++;

		view->renderSpriteQueue_.push_back(spriteItem);
	}
}


void Renderer::Draw(const Sprite& sprite) {
	commandCtx_->commandList->IASetVertexBuffers(0, 1, &sprite.vertexBufferView_);
	commandCtx_->commandList->IASetIndexBuffer(&sprite.indexBufferView_);
	commandCtx_->commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kMaterial), sprite.materialResource_->GetGPUVirtualAddress());

	//textureが指定されていない場合エラー
	if (!Validate(sprite.texture_.id != UINT32_MAX)) {
		return;
	}

	commandCtx_->commandList->SetGraphicsRootDescriptorTable(uint32_t(RootSlot::kTexture), textureManager_->GetGPUHandle(sprite.texture_));

	//描画
	commandCtx_->commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);

}



//=================================
//リソース生成
//=================================

Microsoft::WRL::ComPtr<ID3D12Resource> Renderer::CreateBufferResource(size_t sizeInBytes) {
	D3D12_HEAP_PROPERTIES uploadHeapProperties{};
	uploadHeapProperties.Type = D3D12_HEAP_TYPE_UPLOAD; //UploadHeapを使う
	//頂点リソースの設定
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	resourceDesc.Width = sizeInBytes;
	//バッファの場合はこれらを1にする決まり
	resourceDesc.Height = 1;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.SampleDesc.Count = 1;
	//バッファの場合はこれをする決まり
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	Microsoft::WRL::ComPtr<ID3D12Resource> resource = nullptr;
	HRESULT hr = device_->CreateCommittedResource(&uploadHeapProperties, D3D12_HEAP_FLAG_NONE,
		&resourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(hr));

	return resource;
}


Microsoft::WRL::ComPtr<ID3D12Resource> Renderer::CreateTextureResource(const DirectX::TexMetadata& metadata) {
	//metadataを基にResourceの設定
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Width = UINT(metadata.width);
	resourceDesc.Height = UINT(metadata.height);
	resourceDesc.MipLevels = UINT16(metadata.mipLevels);//mipmapの数
	resourceDesc.DepthOrArraySize = UINT(metadata.arraySize);//奥行or配列textureの配列数
	resourceDesc.Format = metadata.format;
	resourceDesc.SampleDesc.Count = 1;//サンプリングカウント1固定
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION(metadata.dimension);//テクスチャの次元数

	//利用するHeapの設定。特殊な運用
	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;//VRAM上に作成

	//リソースの生成
	Microsoft::WRL::ComPtr<ID3D12Resource> resource = nullptr;
	HRESULT hr = device_->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_COPY_DEST,//データ転送される設定
		nullptr,
		IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(hr));
	return resource;
}

void  Renderer::CreateShaderResourceView(ID3D12Resource* pResource, const D3D12_SHADER_RESOURCE_VIEW_DESC* srvDesc, D3D12_CPU_DESCRIPTOR_HANDLE textureSrvHandleCPU) {
	device_->CreateShaderResourceView(pResource, srvDesc, textureSrvHandleCPU);
}

//=================================
//テクスチャデータのアップロード
//=================================

[[nodiscard]]
Microsoft::WRL::ComPtr<ID3D12Resource> Renderer::UploadTextureData(const Microsoft::WRL::ComPtr<ID3D12Resource>& texture, const DirectX::ScratchImage& mipImages) {
	HRESULT hr = commandCtx_->commandAllocator->Reset();
	assert(SUCCEEDED(hr));
	hr = commandCtx_->commandList->Reset(commandCtx_->commandAllocator, nullptr);
	assert(SUCCEEDED(hr));

	std::vector<D3D12_SUBRESOURCE_DATA> subResources;
	DirectX::PrepareUpload(device_, mipImages.GetImages(), mipImages.GetImageCount(), mipImages.GetMetadata(), subResources);
	uint64_t intermediateSize = GetRequiredIntermediateSize(texture.Get(), 0, UINT(subResources.size()));
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource = CreateBufferResource(intermediateSize);
	UpdateSubresources(commandCtx_->commandList, texture.Get(), intermediateResource.Get(), 0, 0, UINT(subResources.size()), subResources.data());

	//Textureへの転送後は利用できるようにStateはCOPY_DESTからGENERIC_READに変更する
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = texture.Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;
	commandCtx_->commandList->ResourceBarrier(1, &barrier);

	//closeしてキック
	commandCtx_->commandList->Close();
	ID3D12CommandList* commandLists[] = { commandCtx_->commandList };
	commandCtx_->commandQueue->ExecuteCommandLists(1, commandLists);
	(*commandCtx_->fenceValue)++;
	commandCtx_->commandQueue->Signal(commandCtx_->fence, *commandCtx_->fenceValue);

	//実行待ち
	if (commandCtx_->fence->GetCompletedValue() < *commandCtx_->fenceValue) {
		commandCtx_->fence->SetEventOnCompletion(*commandCtx_->fenceValue, commandCtx_->fenceEvent);
		WaitForSingleObject(commandCtx_->fenceEvent, INFINITE);
	}

	return intermediateResource;
}

//=================================
//カメラからレンダービューを検索
//=================================
Renderer::RenderView* Renderer::FindView(Camera* camera) {

	for (RenderView& view : renderViewQueue_) {

		if (view.camera == camera) {
			return &view;
		}
	}

	return nullptr;
}
