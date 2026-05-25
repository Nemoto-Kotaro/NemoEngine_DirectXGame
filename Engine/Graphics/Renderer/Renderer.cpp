#include "Renderer.h"
#include <d3d12.h>
#include <cassert>
#include "externals/DirectXTex/d3dx12.h"

#include "Engine/Debug/DebugUtility/DebugUtility.h"
#include "Engine/Math/Math.h"
#include "Engine/Logger/Logger.h"

#ifdef USE_IMGUI
#include "Engine/Debug/ImGuiManager/ImGuiManager.h"
#include "Engine/Debug/ImGuiUtility/ImGuiUtility.h"
#endif // USE_IMGUI

//=================================
//初期化
//=================================

void Renderer::Initialize(GraphicsDevice* graphicsDevice, DirectXCommon* directXCommon, TextureManager* textureManager, WindowSize resolution) {
	Logger::Log("Renderer::Initialize START\n");
	graphicsDevice_ = graphicsDevice;
	pso_[PSOTypeObject3D].Initialize(graphicsDevice_->GetDevice(), directXCommon->GetShaderCompilerContext());
	textureManager_ = textureManager;

	//シーンテクスチャの生成
	mainSceneTexture_.Create(graphicsDevice->GetDevice(), resolution, graphicsDevice->GetRTVAllocator(), graphicsDevice->GetSRVAllocator(), graphicsDevice->GetDSVAllocator());

	//WVP用のリソースをつくる
	for (uint32_t i = 0; i < kFrameCount; i++) {
		// kFrameCount個分のWVP行列のサイズを まとめて1つのバッファとして生成する
		wvpResource_[i] = graphicsDevice_->CreateBufferResource(sizeof(TransformationMatrix) * kMaxDrawCount);
		wvpResource_[i]->Map(0, nullptr, reinterpret_cast<void**>(&wvpData_[i]));
	}

	Logger::Log("Renderer::Initialize END\n");
}


//=================================
//実行処理
//=================================

void  Renderer::BeginFrame(ID3D12GraphicsCommandList* commandList) {
	activeCameras_.clear();
	renderModelQueue_.clear();
	renderSpriteQueue_.clear();
	currentDrawIndex_ = 0;
}


void  Renderer::Render(FrameContext* currentFrame, D3D12_VIEWPORT* viewport, D3D12_RECT* scissorRect) {
	ID3D12GraphicsCommandList* commandList = currentFrame->commandList.Get();
#ifdef _DEBUG
	///===============MainSceneへの描画===============
	float clearColor[] = { 0.1f,0.25f,0.5f,1.0f };//青っぽい色を指定,RGBA順
	mainSceneTexture_.TransitionToBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET, commandList);

	commandList->RSSetViewports(1, mainSceneTexture_.GetViewport());
	commandList->RSSetScissorRects(1, mainSceneTexture_.GetScissorRect());
	commandList->OMSetRenderTargets(1, mainSceneTexture_.GetRTVCPU(), false, mainSceneTexture_.GetDSVCPU());
	commandList->ClearRenderTargetView(*mainSceneTexture_.GetRTVCPU(), clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(*mainSceneTexture_.GetDSVCPU(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);


#endif // DEBUG

	//描画をおこなう
	for (Camera* camera : activeCameras_) {
		Flush(currentFrame, camera);
	}

#ifdef _DEBUG

	mainSceneTexture_.TransitionToBarrier(D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, commandList);

	commandList->OMSetRenderTargets(1, &currentFrame->rtvHandle, false, nullptr);
	commandList->ClearRenderTargetView(currentFrame->rtvHandle, clearColor, 0, nullptr);
	commandList->RSSetViewports(1, viewport);
	commandList->RSSetScissorRects(1, scissorRect);

#ifdef USE_IMGUI
	ImGui::Begin("Debug Camera Window");
	ImVec2 size = ImGuiCrrentWindowSizeFromAspect(16.0f / 9.0f);
	// 画像状態（PIXEL_SHADER_RESOURCE）になったので、SRVを渡して窓に貼る！
	ImGui::Image(static_cast<ImTextureID>(mainSceneTexture_.GetSRVGPU()->ptr), size, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
	ImGui::End();

#endif // USE_IMGUI
#endif // DEBUG

	///===============ImGuiを描画===============

#ifdef USE_IMGUI
	ImGui::Render();
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
#endif // USE_IMGUI

}

//カメラに描画
void Renderer::Flush(FrameContext* cureentFrame, Camera* camera) {

	//=======あとあとここにフラスタムカリング導入========

	ID3D12GraphicsCommandList* commandList = cureentFrame->commandList.Get();
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	for (uint32_t i = 0; i < PSOTypeCount; i++) {
		assert(i != PSOTypeCount);
		//PSOをセット
		commandList->SetGraphicsRootSignature(pso_[i].GetRootSignature());
		commandList->SetPipelineState(pso_[i].GetObjectPSO());

		//セット中のPSOと一致してるなら
		for (const RenderModelItem& modelItem : renderModelQueue_) {
			if (modelItem.psoType == i) {
				Draw(modelItem, *camera, commandList, cureentFrame->index);
			}
		}

		for (const RenderSpriteItem& spriteItem : renderSpriteQueue_) {
			if (spriteItem.psoType == i) {
				Draw(spriteItem, *camera, commandList, cureentFrame->index);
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


void Renderer::SetCamera(Camera& camera) {
	//カメラを更新しておく
	camera.UpdateMatrix();

	//引数cameraを検索
	std::vector<Camera*>::iterator it = std::find(activeCameras_.begin(), activeCameras_.end(), &camera);

	//なかったら追加
	if (it == activeCameras_.end()) {
		activeCameras_.push_back(&camera);
	}
}


//=================================
//ライト
//=================================

void Renderer::SetLight(DirectionalLight& light) {
	renderDirectionalLight_ = &light;
	renderDirectionalLight_->UpdateGPUData();
}

//=================================
//モデル
//=================================


void Renderer::Submit(Model& model) {
	model.MaterialUpdate();
	RenderModelItem modelItem;
	modelItem.psoType = psoType_;
	modelItem.resouce = &model.resouce_;
	modelItem.texture = &model.texture_;
	modelItem.layerMask = model.layerMask_;
	modelItem.world = MakeAffineMatrix(model.transform_);
	modelItem.wvpBufferIndex = currentDrawIndex_;
	currentDrawIndex_++;

	renderModelQueue_.push_back(modelItem);
}

void Renderer::Draw(const RenderModelItem& model, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
	TransformationMatrix* wvp = &wvpData_[frame][model.wvpBufferIndex];
	wvp->world = model.world;
	wvp->wvp = MatrixMath::Multiply(model.world, camera.GetViewProjection3DMatrix());

	D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = wvpResource_[frame]->GetGPUVirtualAddress() + model.wvpBufferIndex * sizeof(TransformationMatrix);
	static_assert(sizeof(TransformationMatrix) == 256);
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootTransform, cbvAddress);
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootLight, renderDirectionalLight_->directionalLightResource_->GetGPUVirtualAddress());
	commandList->IASetVertexBuffers(0, 1, &model.resouce->vertexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootMaterial, model.resouce->materialResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootDescriptorTable(RootSlot::kRootTexture, model.texture->GetGPUHandle());
	assert(UINT(model.resouce->modelData_.vertices.size()) != 0);
	//描画
	commandList->DrawInstanced(UINT(model.resouce->modelData_.vertices.size()), 1, 0, 0);
}



//=================================
//スプライト
//=================================

void Renderer::Submit(Sprite& sprite) {
	sprite.UpdateGPUData();
	RenderSpriteItem spriteItem;
	spriteItem.psoType = psoType_;
	spriteItem.resouce = &sprite.resouce_;
	spriteItem.texture = &sprite.texture_;
	spriteItem.layerMask = sprite.layerMask_;
	spriteItem.world = Make2DAffineMatrix(sprite.transform_);
	spriteItem.wvpBufferIndex = currentDrawIndex_;
	currentDrawIndex_++;

	renderSpriteQueue_.push_back(spriteItem);
}


void Renderer::Draw(const RenderSpriteItem& sprite, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
	TransformationMatrix* wvp = &wvpData_[frame][sprite.wvpBufferIndex];
	wvp->world = sprite.world;
	wvp->wvp = MatrixMath::Multiply(sprite.world, camera.GetViewProjection2DMatrix());

	D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = wvpResource_[frame]->GetGPUVirtualAddress();
	cbvAddress += sprite.wvpBufferIndex * sizeof(TransformationMatrix);
	static_assert(sizeof(TransformationMatrix) == 256);
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootTransform, cbvAddress);
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootLight, renderDirectionalLight_->directionalLightResource_->GetGPUVirtualAddress());

	commandList->IASetVertexBuffers(0, 1, &sprite.resouce->vertexBufferView_);
	commandList->IASetIndexBuffer(&sprite.resouce->indexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootMaterial, sprite.resouce->materialResource_->GetGPUVirtualAddress());

	//textureが指定されていない場合エラー
	if (!Validate(sprite.texture->GetGPUHandle().ptr != 0)) {
		return;
	}

	commandList->SetGraphicsRootDescriptorTable(RootSlot::kRootTexture, sprite.texture->GetGPUHandle());

	//描画
	commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

