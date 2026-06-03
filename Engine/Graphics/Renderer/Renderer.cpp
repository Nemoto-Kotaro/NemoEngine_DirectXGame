#include "Renderer.h"
#include <d3d12.h>
#include <cassert>
#include "externals/DirectXTex/d3dx12.h"

#include "Engine/Debug/DebugUtility/DebugUtility.h"
#include "Engine/Math/Math.h"
#include "Engine/Assets/Model/Model.h"
#include "Engine/Assets/Sprite/Sprite.h"
#include "Engine/Graphics/Lighting/DirectionalLight/DirectionalLight.h"
#include "Engine/Core/Clock/Clock.h"

#include "Engine/Graphics/AssetsManager/AssetsManager.h"
#include "Engine/Graphics/DirectXCommon/DirectXCommon.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Engine/Graphics/Camera/Camera.h"
#include "Engine/Logger/Logger.h"

#ifdef USE_IMGUI
#include "Engine/Debug/ImGuiManager/ImGuiManager.h"
#include "Engine/Debug/ImGuiUtility/ImGuiUtility.h"
#endif // USE_IMGUI

//=================================
//初期化
//=================================

void Renderer::Initialize(GraphicsDevice* graphicsDevice, DirectXCommon* directXCommon, AssetsManager* assetsManager, Clock* clock, WindowSize resolution, WindowSize windowSize) {
	Logger::Log("Renderer::SceneInitialize START\n");
#ifdef _DEBUG
	isDebugWindow_ = true;
#endif // _DEBUG


	graphicsDevice_ = graphicsDevice;
	psoManager_.Initialize(graphicsDevice_->GetDevice(), directXCommon->GetShaderCompilerContext());
	assetsManager_ = assetsManager;
	clock_ = clock;

	//シーンテクスチャの生成
	mainSceneTexture_.Create(graphicsDevice->GetDevice(), resolution, graphicsDevice);


	//フレームバッファ初期化
	frameBufferResource_ = graphicsDevice_->CreateBufferResource(sizeof(FrameBuffer));
	frameBufferResource_->Map(0, nullptr, reinterpret_cast<void**>(&frameBufferData_));
	frameBufferData_->time = 0.0f;


	//WVP用のリソースをつくる
	for (uint32_t i = 0; i < kFrameCount; i++) {
		// kFrameCount個分のWVP行列のサイズを まとめて1つのバッファとして生成する
		wvpConstantBuffer_[i].Initialize(graphicsDevice_, sizeof(TransformationMatrix), kMaxDrawCount);
		materialConstantBuffer_[i].Initialize(graphicsDevice_, sizeof(MaterialData), kMaxDrawCount);
	}

	windowSize_ = windowSize;

	//デフォルトテクスチャ
	whiteTexture_ = assetsManager_->GetTextureManager()->Load("resources/white1x1.png");
	ScreenResource(graphicsDevice_);

	Logger::Log("Renderer::SceneInitialize END\n");
}


//=================================
//実行処理
//=================================

void  Renderer::BeginFrame(ID3D12GraphicsCommandList* commandList) {
	activeCameras_.clear();
	renderModelQueue_.clear();
	renderSpriteQueue_.clear();
	renderPrimitiveQueue_.clear();
	wvpCurrentIndex_ = 0;
	materialCurrentIndex_ = 0;
}


void  Renderer::Render(FrameContext* currentFrame, D3D12_VIEWPORT* viewport, D3D12_RECT* scissorRect, D3D12_CPU_DESCRIPTOR_HANDLE* dsvHandle) {
	ID3D12GraphicsCommandList* commandList = currentFrame->commandList.Get();

	///===============MainSceneへの描画===============
	float clearColor[] = { 0.1f,0.25f,0.5f,1.0f };//青っぽい色を指定,RGBA順
	mainSceneTexture_.TransitionToBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET, commandList);

	commandList->RSSetViewports(1, mainSceneTexture_.GetViewport());
	commandList->RSSetScissorRects(1, mainSceneTexture_.GetScissorRect());
	commandList->OMSetRenderTargets(1, mainSceneTexture_.GetRTVCPU(), false, mainSceneTexture_.GetDSVCPU());
	commandList->ClearRenderTargetView(*mainSceneTexture_.GetRTVCPU(), clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(*mainSceneTexture_.GetDSVCPU(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);



	//描画をおこなう
	for (Camera* camera : activeCameras_) {
		Flush(currentFrame, camera);
	}

	mainSceneTexture_.TransitionToBarrier(D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, commandList);


#ifdef _DEBUG
#ifdef USE_IMGUI

	if (isDebugWindow_) {
		//ゲーム画面のように貼る
		ImGui::Begin("Debug Camera Window");
		ImVec2 size = ImGuiUtility::ImGuiCurrentWindowSizeFromAspect(16.0f / 9.0f);
		ImGui::Image(static_cast<ImTextureID>(mainSceneTexture_.GetSRVGPU()->ptr), size, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
		ImGui::End();
	}

#endif // USE_IMGUI
#endif // DEBUG



	//=============================
	//↓ここからスワップチェインバッファ↓
	//=============================

	commandList->OMSetRenderTargets(1, &currentFrame->rtvHandle, false, dsvHandle);
	commandList->ClearRenderTargetView(currentFrame->rtvHandle, clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(*dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	commandList->RSSetViewports(1, viewport);
	commandList->RSSetScissorRects(1, scissorRect);

	//画面全体に表示
	if (!isDebugWindow_) {
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature());
		commandList->SetPipelineState(psoManager_.GetPSO(PSOType::Object3D));
		commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootFrame, frameBufferResource_->GetGPUVirtualAddress());
		commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootTransform, screenWVPResource_->GetGPUVirtualAddress());
		commandList->IASetVertexBuffers(0, 1, &screenVertexBufferView_);
		commandList->IASetIndexBuffer(&screenIndexBufferView_);
		commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootMaterial, screenMaterialResource_->GetGPUVirtualAddress());
		commandList->SetGraphicsRootDescriptorTable(RootSlot::kRootTexture, *mainSceneTexture_.GetSRVGPU());

		//描画
		commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
	}


	///===============ImGuiを描画===============

#ifdef USE_IMGUI
	ImGui::Render();
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
#endif // USE_IMGUI

}





//カメラに描画
void Renderer::Flush(FrameContext* currentFrame, Camera* camera) {
	ID3D12GraphicsCommandList* commandList = currentFrame->commandList.Get();


	//=======あとあとここにカリング導入========


	//ルートシグネイチャは全て共有
	commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature());


	//ライトの更新をしておく
	frameBufferData_->directionalLight = directionalLight_->GetDirectionalLightData();
	frameBufferData_->time = clock_->GetTotalTime();
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootFrame, frameBufferResource_->GetGPUVirtualAddress());

	//一旦は三角形のみ
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	for (uint32_t i = 0; i < static_cast<uint32_t>(PSOType::Count); i++) {
		assert(i != static_cast<uint32_t>(PSOType::Count));
		//PSOをセット
		commandList->SetPipelineState(psoManager_.GetPSO(static_cast<PSOType>(i)));

		//セット中のPSOと一致してるなら
		for (const RenderModelItem& modelItem : renderModelQueue_) {
			if (static_cast<uint32_t>(modelItem.psoType) == i) {
				ExecuteDrawCall(modelItem, *camera, commandList, currentFrame->index);
			}
		}

		for (const RenderSpriteItem& spriteItem : renderSpriteQueue_) {
			if (static_cast<uint32_t>(spriteItem.psoType) == i) {
				ExecuteDrawCall(spriteItem, *camera, commandList, currentFrame->index);
			}
		}

		for (const RenderItem& renderItem : renderPrimitiveQueue_) {
			if (static_cast<uint32_t>(renderItem.psoType) == i) {
				ExecuteDrawCall(renderItem, *camera, commandList, currentFrame->index);
			}
		}
	}
}

//=================================
//使うPSOの切り替え
//=================================


//=================================
//カメラ
//=================================


void Renderer::SetCamera(Camera* camera) {
	//カメラを更新しておく
	camera->UpdateMatrix();

	//引数cameraを検索
	std::vector<Camera*>::iterator it = std::find(activeCameras_.begin(), activeCameras_.end(), camera);

	//なかったら追加
	if (it == activeCameras_.end()) {
		activeCameras_.push_back(camera);
	}
}


//=================================
//ライト
//=================================

void Renderer::SetLight(DirectionalLight& light) {
	directionalLight_ = &light;
}

//=================================
//モデル
//=================================


void Renderer::Submit(Model& model,const Transform& transform) {
	RenderModelItem modelItem;
	modelItem.psoType = PSOType::Object3D;
	modelItem.model = model;
	modelItem.world = MakeAffineMatrix(transform);

	renderModelQueue_.push_back(modelItem);
}

void Renderer::ExecuteDrawCall(const RenderModelItem& renderItem, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
	TransformationMatrix* wvp = reinterpret_cast<TransformationMatrix*>(wvpConstantBuffer_[frame].Allocate(wvpCurrentIndex_));
	wvp->world = renderItem.world;
	wvp->wvp = MatrixMath::Multiply(renderItem.world, camera.GetViewProjection3DMatrix());
	D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = wvpConstantBuffer_[frame].GetGPUAddress(wvpCurrentIndex_);
	wvpCurrentIndex_++;
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootTransform, cbvAddress);
	commandList->IASetVertexBuffers(0, 1, &renderItem.model.meshHandle_.GetHandle()->vertexBufferView_);

	MaterialData* material = reinterpret_cast<MaterialData*>(materialConstantBuffer_[frame].Allocate(materialCurrentIndex_));
	material->color = renderItem.model.material_.color;
	material->enableLighting = renderItem.model.material_.enableLighting;
	material->uvTransform = Make2DAffineMatrix(renderItem.model.material_.uvTransform);
	cbvAddress = materialConstantBuffer_[frame].GetGPUAddress(materialCurrentIndex_);
	materialCurrentIndex_++;
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootMaterial, cbvAddress);

	Texture texture = renderItem.model.texture_;
	if (renderItem.model.texture_.handle.ptr == 0) {
		texture = whiteTexture_;
	}

	commandList->SetGraphicsRootDescriptorTable(RootSlot::kRootTexture, texture.handle);
	assert(renderItem.model.meshHandle_.GetHandle()->indexCount != 0);
	//描画
	commandList->DrawInstanced(renderItem.model.meshHandle_.GetHandle()->indexCount, 1, 0, 0);
}



//=================================
//スプライト
//=================================

void Renderer::Submit(Sprite& sprite, const Transform2D& transform) {
	RenderSpriteItem spriteItem;
	spriteItem.psoType = PSOType::Object3D;
	spriteItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Quad);
	spriteItem.material = sprite.material_;
	spriteItem.texture = sprite.texture_;
	spriteItem.layerMask = sprite.layerMask_;
	spriteItem.world = Make2DAffineMatrix(sprite.transform_);

	renderSpriteQueue_.push_back(spriteItem);
}


void Renderer::ExecuteDrawCall(const RenderSpriteItem& sprite, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
	TransformationMatrix* wvp = reinterpret_cast<TransformationMatrix*>(wvpConstantBuffer_[frame].Allocate(wvpCurrentIndex_));
	wvp->world = sprite.world;
	wvp->wvp = MatrixMath::Multiply(sprite.world, camera.GetViewProjection2DMatrix());
	D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = wvpConstantBuffer_[frame].GetGPUAddress(wvpCurrentIndex_);
	wvpCurrentIndex_++;

	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootTransform, cbvAddress);

	commandList->IASetVertexBuffers(0, 1, &sprite.meshResource->vertexBufferView_);
	commandList->IASetIndexBuffer(&sprite.meshResource->indexBufferView_);

	MaterialData* material = reinterpret_cast<MaterialData*>(materialConstantBuffer_[frame].Allocate(materialCurrentIndex_));
	material->color = sprite.material.color;
	material->enableLighting = sprite.material.enableLighting;
	material->uvTransform = Make2DAffineMatrix(sprite.material.uvTransform);
	cbvAddress = materialConstantBuffer_[frame].GetGPUAddress(materialCurrentIndex_);
	materialCurrentIndex_++;
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootMaterial, cbvAddress);

	//textureが指定されていない場合エラー
	assert(sprite.texture.handle.ptr != 0);

	commandList->SetGraphicsRootDescriptorTable(RootSlot::kRootTexture, sprite.texture.handle);

	//描画
	commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
}


//=================================
//プリミティブ
//=================================

void Renderer::SubmitTriangle(const Transform& world, const Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
	RenderItem renderItem;
	renderItem.psoType = PSOType::Object3D;
	renderItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Triangle);
	renderItem.texture = texture;
	renderItem.layerMask = Layer_Object;
	renderItem.world = MakeAffineMatrix(world);
	renderItem.color = color;
	renderItem.enableLighting = false;
	renderItem.uvTransform = Make2DAffineMatrix(uvTransform);

	renderPrimitiveQueue_.push_back(renderItem);
}

void SubmitLine(const Transform& world, const Vector4& color) {
	//未実装
}

void Renderer::SubmitQuad(const Transform& world, const Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
	RenderItem renderItem;
	renderItem.psoType = PSOType::Object3D;
	renderItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Quad);
	renderItem.texture = texture;
	renderItem.layerMask = Layer_Object;
	renderItem.world = MakeAffineMatrix(world);
	renderItem.color = color;
	renderItem.enableLighting = false;
	renderItem.uvTransform = Make2DAffineMatrix(uvTransform);

	renderPrimitiveQueue_.push_back(renderItem);
}

void Renderer::SubmitSphere(const Transform& world, const  Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
	RenderItem renderItem;
	renderItem.psoType = PSOType::Object3D;
	renderItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Sphere);
	renderItem.texture = texture;
	renderItem.layerMask = Layer_Object;
	renderItem.world = MakeAffineMatrix(world);
	renderItem.color = color;
	renderItem.enableLighting = true;
	renderItem.uvTransform = Make2DAffineMatrix(uvTransform);

	renderPrimitiveQueue_.push_back(renderItem);
}

void Renderer::SubmitTunnel(const Transform& world) {
	RenderItem renderItem;
	renderItem.psoType = PSOType::SpiralTunnel;
	renderItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Tunnel);
	renderItem.texture = whiteTexture_;
	renderItem.layerMask = Layer_Object;
	renderItem.world = MakeAffineMatrix(world);

	renderPrimitiveQueue_.push_back(renderItem);
}


void Renderer::ExecuteDrawCall(const RenderItem& primitive, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
	TransformationMatrix* wvp = reinterpret_cast<TransformationMatrix*>(wvpConstantBuffer_[frame].Allocate(wvpCurrentIndex_));
	wvp->world = primitive.world;
	wvp->wvp = MatrixMath::Multiply(primitive.world, camera.GetViewProjection3DMatrix());
	D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = wvpConstantBuffer_[frame].GetGPUAddress(wvpCurrentIndex_);
	wvpCurrentIndex_++;

	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootTransform, cbvAddress);
	MaterialData* material = reinterpret_cast<MaterialData*>(materialConstantBuffer_[frame].Allocate(materialCurrentIndex_));
	material->color = primitive.color;
	material->enableLighting = primitive.enableLighting;
	material->uvTransform = primitive.uvTransform;
	cbvAddress = materialConstantBuffer_[frame].GetGPUAddress(materialCurrentIndex_);
	materialCurrentIndex_++;
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootMaterial, cbvAddress);

	commandList->IASetVertexBuffers(0, 1, &primitive.meshResource->vertexBufferView_);
	assert(primitive.texture.handle.ptr != 0);
	commandList->SetGraphicsRootDescriptorTable(RootSlot::kRootTexture, primitive.texture.handle);

	//描画
	if (primitive.meshResource->indexResource_ != nullptr) {
		commandList->IASetIndexBuffer(&primitive.meshResource->indexBufferView_);
		commandList->DrawIndexedInstanced(primitive.meshResource->indexCount, 1, 0, 0, 0);
	} else {
		commandList->DrawInstanced(primitive.meshResource->indexCount, 1, 0, 0);
	}
}

//=================================
//メインの画面用
//=================================
void Renderer::ScreenResource(GraphicsDevice* graphicsDevice) {

	//---------スプライト用の頂点リソース---------
	screenVertexResource_ = graphicsDevice->CreateBufferResource(sizeof(VertexData) * 6);

	//リソースの先頭をアドレスから使う
	screenVertexBufferView_.BufferLocation = screenVertexResource_->GetGPUVirtualAddress();
	//使用するリソースのサイズは頂点分のサイズ
	screenVertexBufferView_.SizeInBytes = sizeof(VertexData) * 4;
	//1頂点あたりのサイズ
	screenVertexBufferView_.StrideInBytes = sizeof(VertexData);

	screenVertexData_ = nullptr;
	screenVertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&screenVertexData_));

	//四角形
	screenVertexData_[0].position = { 0.0f,  1.0f, 0.0f, 1.0f };
	screenVertexData_[0].texcoord = { 0.0f,1.0f };
	screenVertexData_[0].normal = { 0.0f,0.0f,-1.0f };
	screenVertexData_[1].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	screenVertexData_[1].texcoord = { 0.0f,0.0f };
	screenVertexData_[1].normal = { 0.0f,0.0f,-1.0f };
	screenVertexData_[2].position = { 1.0f,  1.0f, 0.0f, 1.0f };
	screenVertexData_[2].texcoord = { 1.0f,1.0f };
	screenVertexData_[2].normal = { 0.0f,0.0f,-1.0f };
	screenVertexData_[3].position = { 1.0f, 0.0f, 0.0f, 1.0f };
	screenVertexData_[3].texcoord = { 1.0f,0.0f };
	screenVertexData_[3].normal = { 0.0f,0.0f,-1.0f };

	//---------indexリソース---------
	screenIndexResource_ = graphicsDevice->CreateBufferResource(sizeof(uint32_t) * 6);

	screenIndexBufferView_.BufferLocation = screenIndexResource_->GetGPUVirtualAddress();//リソースの先頭アドレスから使う
	screenIndexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;//index6つ分のサイズ
	screenIndexBufferView_.Format = DXGI_FORMAT_R32_UINT;//indexはuint32_tとする

	screenIndexData_ = nullptr;
	screenIndexResource_->Map(0, nullptr, reinterpret_cast<void**>(&screenIndexData_));
	screenIndexData_[0] = 0; screenIndexData_[1] = 1; screenIndexData_[2] = 2;
	screenIndexData_[3] = 1; screenIndexData_[4] = 3; screenIndexData_[5] = 2;


	//---------マテリアル用のリソースを作る---------
	screenMaterialResource_ = graphicsDevice->CreateBufferResource(sizeof(MaterialData));
	//マテリアル用にデータを書き込む
	screenMaterialData_ = nullptr;
	//書きこむためのアドレス取得
	screenMaterialResource_->Map(0, nullptr, reinterpret_cast<void**>(&screenMaterialData_));

	//初期色は白
	screenMaterialData_->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
	screenMaterialData_->enableLighting = false;
	screenMaterialData_->uvTransform = MatrixMath::MakeIdentity4x4();

	screenWVPResource_ = graphicsDevice->CreateBufferResource(sizeof(TransformationMatrix));
	screenWVPResource_->Map(0, nullptr, reinterpret_cast<void**>(&screenWVPData_));

	screenWVPData_->world = Make2DAffineMatrix(Transform2D({ static_cast<float>(windowSize_.width),static_cast<float>(windowSize_.height) }, 0.0f, { 0.0f,0.0f }));
	screenWVPData_->wvp = MatrixMath::Multiply(screenWVPData_->world, MakeOrthographicMatrix(0.0f, 0.0f, static_cast<float>(windowSize_.width), static_cast<float>(windowSize_.height), 0.0f, 1.0f));
}


//=================================
//コンスタントバッファ定義
//=================================


void  Renderer::ConstantBufferPool::Initialize(GraphicsDevice* graphicsDevice, uint32_t elementSize, uint32_t maxCount) {
	elementSize_ = elementSize;
	maxCount_ = maxCount;

	// 256バイトアライン（DX12ルール）
	stride_ = (elementSize + 255) & ~255;
	uint64_t bufferSize = static_cast<uint64_t>(stride_) * maxCount_;


	buffer_ = graphicsDevice->CreateBufferResource(bufferSize);
	buffer_->Map(0, nullptr, reinterpret_cast<void**>(&mapped_));
}

uint8_t* Renderer::ConstantBufferPool::Allocate(uint32_t& outIndex) {
	if (outIndex >= maxCount_) {
		assert(false && "CBPool overflow");
	}

	return mapped_ + (outIndex * stride_);
}

D3D12_GPU_VIRTUAL_ADDRESS Renderer::ConstantBufferPool::GetGPUAddress(uint32_t index) const {
	return buffer_->GetGPUVirtualAddress() + (index * stride_);
}