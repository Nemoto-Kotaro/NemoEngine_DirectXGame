#include "Renderer.h"
#include <d3d12.h>
#include <cassert>
#include "externals/DirectXTex/d3dx12.h"

#include "Engine/Debug/DebugUtility/DebugUtility.h"
#include "Engine/Math/Math.h"
#include "Engine/Logger/Logger.h"

//=================================
//初期化
//=================================

void Renderer::Initialize(GraphicsDevice* graphicsDevice, DirectXCommon* directXCommon, TextureManager* textureManager) {
	graphicsDevice_ = graphicsDevice;
	pso_[PSOTypeObject3D].Initialize(graphicsDevice_->GetDevice(), directXCommon->GetShaderCompilerContext());
	textureManager_ = textureManager;


	//WVP用のリソースをつくる
	for (uint32_t i = 0; i < kFrameCount; i++) {
		// kFrameCount個分のWVP行列のサイズを まとめて1つのバッファとして生成する
		wvpResource_[i] = graphicsDevice_->CreateBufferResource(sizeof(TransformationMatrix) * kMaxDrawCount);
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


void Renderer::Flush(uint32_t frameIndex, ID3D12GraphicsCommandList* commandList) {
	Logger::Log(std::format("Renderer CommandList {:p}\n", static_cast<void*>(commandList)));
	renderDirectionalLight_->UpdateGPUData();
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	for (const RenderView& view : renderViewQueue_) {
		//カメラを更新
		view.camera->UpdateMatrix();

		for (uint32_t i = 0; i < PSOTypeCount; i++) {
			assert(i != PSOTypeCount);
			//PSOをセット
			commandList->SetGraphicsRootSignature(pso_[i].GetRootSignature());
			commandList->SetPipelineState(pso_[i].GetObjectPSO());



			//セット中のPSOと一致してるなら
			for (const RenderModelItem& modelItem : view.renderModelQueue_) {
				if (modelItem.psoType == i) {
					uint32_t idx = modelItem.wvpBufferIndex;
					TransformationMatrix* wvp = &wvpData_[frameIndex][idx];

					wvp->World = modelItem.world;
					wvp->WVP = MatrixMath::Multiply(modelItem.world, view.camera->GetViewProjection3DMatrix());

					D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = wvpResource_[frameIndex]->GetGPUVirtualAddress();
					cbvAddress += idx * sizeof(TransformationMatrix);
					static_assert(sizeof(TransformationMatrix) == 256);
					commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kTransform), cbvAddress);
					commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kLight), renderDirectionalLight_->directionalLightResource_->GetGPUVirtualAddress());

					Draw(*modelItem.model, commandList);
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
					static_assert(sizeof(TransformationMatrix) == 256);
					commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kTransform), cbvAddress);
					commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kLight), renderDirectionalLight_->directionalLightResource_->GetGPUVirtualAddress());
					
					Draw(*spriteItem.sprite, commandList);
				}
			}
		}
	}
}

//=================================
//使うPSOの切り替え
//=================================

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

void Renderer::Draw(const Model& model, ID3D12GraphicsCommandList* commandList) {
	commandList->IASetVertexBuffers(0, 1, &model.vertexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kMaterial), model.materialResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootDescriptorTable(uint32_t(RootSlot::kTexture), textureManager_->GetGPUHandle(model.texture_));
	assert(UINT(model.modelData_.vertices.size()) != 0);
	//描画
	commandList->DrawInstanced(UINT(model.modelData_.vertices.size()), 1, 0, 0);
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


void Renderer::Draw(const Sprite& sprite, ID3D12GraphicsCommandList* commandList) {
	commandList->IASetVertexBuffers(0, 1, &sprite.vertexBufferView_);
	commandList->IASetIndexBuffer(&sprite.indexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(uint32_t(RootSlot::kMaterial), sprite.materialResource_->GetGPUVirtualAddress());

	//textureが指定されていない場合エラー
	if (!Validate(sprite.texture_.id != UINT32_MAX)) {
		return;
	}

	commandList->SetGraphicsRootDescriptorTable(uint32_t(RootSlot::kTexture), textureManager_->GetGPUHandle(sprite.texture_));

	//描画
	commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);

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


