#include "Renderer.h"
#include <d3d12.h>
#include <cassert>
#include <algorithm>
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


	//WVP用のリソースをつくる
	for (uint32_t i = 0; i < kFrameCount; i++) {
		//フレームバッファ初期化
		frameBufferResource_[i] = graphicsDevice_->CreateBufferResource(sizeof(FrameBuffer));
		frameBufferResource_[i]->Map(0, nullptr, reinterpret_cast<void**>(&frameBufferData_[i]));
		frameBufferData_[i]->time = 0.0f;

		// kFrameCount個分のWVP行列のサイズを まとめて1つのバッファとして生成する
		wvpConstantBuffer_[i].Initialize(graphicsDevice_, sizeof(TransformationMatrix), kMaxDrawCount);
		materialConstantBuffer_[i].Initialize(graphicsDevice_, sizeof(MaterialData), kMaxDrawCount);
		uint32_t bufferSize = sizeof(LineVertex) * (kMaxLineDrawCount * 2);
		lineVertexResource_[i] = graphicsDevice_->CreateBufferResource(bufferSize);
		lineVertexResource_[i]->Map(0, nullptr, reinterpret_cast<void**>(&lineVertexData_[i]));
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
	renderOpaque2DQueue_.clear();
	renderOpaqueQueue_.clear();
	renderTransparentQueue_.clear();
	renderLineQueue_.clear();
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
		ImGui::Begin("GameView", nullptr, ImGuiWindowFlags_NoBringToFrontOnFocus);
		ImVec2 size = ImGuiUtility::ImGuiCurrentWindowSizeFromAspect(16.0f / 9.0f);
		ImGui::Image((ImTextureID)(mainSceneTexture_.GetSRVGPU()->ptr), size, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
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
		commandList->SetPipelineState(psoManager_.GetPSO(PSOType::Transparent));
		commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootFrame, frameBufferResource_[currentFrame->index]->GetGPUVirtualAddress());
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
	frameBufferData_[currentFrame->index]->directionalLight = directionalLight_->GetDirectionalLightData();
	frameBufferData_[currentFrame->index]->time = clock_->GetTotalTime();
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootFrame, frameBufferResource_[currentFrame->index]->GetGPUVirtualAddress());


	//基本
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	
	RenderOpaque(renderOpaqueQueue_, camera->GetViewProjection3DMatrix(), currentFrame);
	RenderTransparent(renderTransparentQueue_, camera, camera->GetViewProjection3DMatrix(), currentFrame);

	//line描画
	ExecuteLineDrawCall(camera, commandList, currentFrame->index);

	RenderOpaque(renderOpaque2DQueue_, camera->GetViewProjection2DMatrix(), currentFrame);
	RenderTransparent(renderTransparent2DQueue_, camera, camera->GetViewProjection2DMatrix(), currentFrame);
}

void Renderer::RenderOpaque(const std::vector<RenderItem>& queue, const Matrix4x4& cameraMatrix,FrameContext* currentFrame) {
	ID3D12GraphicsCommandList* commandList = currentFrame->commandList.Get();
	for (uint32_t i = 0; i < static_cast<uint32_t>(PSOType::Count); i++) {
		if (psoManager_.GetPSOInfo(static_cast<PSOType>(i)).isTransparent) {
			continue;
		}

		assert(i != static_cast<uint32_t>(PSOType::Count));
		//PSOをセット
		commandList->SetPipelineState(psoManager_.GetPSO(static_cast<PSOType>(i)));

		for (const RenderItem& renderItem : queue) {
			if (static_cast<uint32_t>(renderItem.material.psoType) == i) {
				ExecuteDrawCall(renderItem, cameraMatrix, commandList, currentFrame->index);
			}
		}
	}
}

void Renderer::RenderTransparent(const std::vector<RenderItem>& queue, Camera* camera,const Matrix4x4& cameraMatrix, FrameContext* currentFrame) {
	ID3D12GraphicsCommandList* commandList = currentFrame->commandList.Get();
	// 視線方向への奥行き(view-space depth)を事前計算してソートキーにする
	// comparator内で毎回GetWorldPositionを呼び直すとO(n log n)回分の冗長な計算になるため
	Vector3 cameraPos = camera->transform_.translate;
	Vector3 cameraForward = camera->GetAxis().forward;

	std::vector<std::pair<float, const RenderItem*>> sortKeys;
	sortKeys.reserve(queue.size());
	for (const RenderItem& item : queue) {
		Vector3 toItem = GetWorldPosition(item.world) - cameraPos;
		float depth = Vector3Math::Dot(toItem, cameraForward);
		sortKeys.emplace_back(depth, &item);
	}

	std::sort(sortKeys.begin(), sortKeys.end(),
		[](const auto& a, const auto& b) {
		return a.first > b.first; // 奥(depthが大きい)ものから先に描画
	});

	PSOType currentPSO = PSOType::Count;

	// 透明のオブジェクトは順番重要
	// ソートの順を崩さないためPSO変更回数<描画順を優先
	for (const auto& [depth, itemPtr] : sortKeys) {
		const RenderItem& renderItem = *itemPtr;
		if (renderItem.material.psoType != currentPSO) {
			currentPSO = renderItem.material.psoType;
			commandList->SetPipelineState(psoManager_.GetPSO(currentPSO));
		}
		ExecuteDrawCall(renderItem, cameraMatrix, commandList, currentFrame->index);
	}
}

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

void Renderer::Submit(Model& model, const Transform& transform) {
	RenderItem modelItem;
	modelItem.meshResource = model.meshHandle_.GetHandle();
	modelItem.material = model.material_;
	modelItem.texture = model.texture_;
	modelItem.layerMask = model.layerMask_;
	modelItem.world = MakeAffineMatrix(transform);
	if (psoManager_.GetPSOInfo(modelItem.material.psoType).isTransparent) {
		renderTransparentQueue_.push_back(modelItem);
		return;
	}

	renderOpaqueQueue_.push_back(modelItem);
}

//本来は専用Viewport用意するべきらしいが現状はAxisくらいなのでこれで十分
//必要になったら追加
void Renderer::Submit2D(Model& model, Transform& transform) {
	RenderItem model2DItem;
	model2DItem.meshResource = model.meshHandle_.GetHandle();
	model2DItem.material = model.material_;
	model2DItem.texture = model.texture_;
	model2DItem.layerMask = model.layerMask_;
	model2DItem.world = MakeAffineMatrix(transform);


	model2DItem.world = MakeFlipYMatrix()* model2DItem.world ;

	if (psoManager_.GetPSOInfo(model2DItem.material.psoType).isTransparent) {
		renderTransparent2DQueue_.push_back(model2DItem);
		return;
	}

	renderOpaque2DQueue_.push_back(model2DItem);
}


void Renderer::Submit(Model& model, const Matrix4x4& world, RenderDimension dimension) {
	RenderItem modelItem;
	modelItem.meshResource = model.meshHandle_.GetHandle();
	modelItem.material = model.material_;
	modelItem.texture = model.texture_;
	modelItem.layerMask = model.layerMask_;
	modelItem.world = world;

	switch (dimension) {
		case RenderDimension::Render2D:
		modelItem.world = MakeFlipYMatrix()* modelItem.world ;
		if (psoManager_.GetPSOInfo(modelItem.material.psoType).isTransparent) {
			renderTransparent2DQueue_.push_back(modelItem);
			return;
		}

		renderOpaque2DQueue_.push_back(modelItem);
		break;
		case RenderDimension::Render3D:
		if (psoManager_.GetPSOInfo(modelItem.material.psoType).isTransparent) {
			renderTransparentQueue_.push_back(modelItem);
			return;
		}

		renderOpaqueQueue_.push_back(modelItem);
		break;
		default:
		break;
	}
}

//=================================
//スプライト
//=================================

void Renderer::Submit(Sprite& sprite, const Transform2D& transform) {
	RenderItem spriteItem;
	spriteItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Quad);
	spriteItem.material = sprite.material_;
	spriteItem.texture = sprite.texture_;
	spriteItem.layerMask = sprite.layerMask_;
	spriteItem.world = Make2DAffineMatrix(transform);


	spriteItem.world = MakeFlipYMatrix() * spriteItem.world ;
	if (psoManager_.GetPSOInfo(spriteItem.material.psoType).isTransparent) {
		renderTransparent2DQueue_.push_back(spriteItem);
		return;
	}

	renderOpaque2DQueue_.push_back(spriteItem);
}



void  Renderer::Submit(Sprite& sprite, const Matrix4x4& world, RenderDimension dimension) {
	RenderItem spriteItem;
	spriteItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Quad);
	spriteItem.material = sprite.material_;
	spriteItem.texture = sprite.texture_;
	spriteItem.layerMask = sprite.layerMask_;
	spriteItem.world = world;

	switch (dimension) {
		case RenderDimension::Render2D:
		spriteItem.world = MakeFlipYMatrix() * spriteItem.world;
		if (psoManager_.GetPSOInfo(spriteItem.material.psoType).isTransparent) {
			renderTransparent2DQueue_.push_back(spriteItem);
			return;
		}

		renderOpaque2DQueue_.push_back(spriteItem);
		break;
		case RenderDimension::Render3D:
		if (psoManager_.GetPSOInfo(spriteItem.material.psoType).isTransparent) {
			renderTransparentQueue_.push_back(spriteItem);
			return;
		}

		renderOpaqueQueue_.push_back(spriteItem);
		break;
		default:
		break;
	}
}


//=================================
//プリミティブ
//=================================

void Renderer::SubmitLine(const Vector3& start, const Vector3& end, const Vector4& color) {
	RenderLineItem line;
	line.start = start;
	line.end = end;
	line.color = color;
	line.color.w = 1.0f;
	renderLineQueue_.push_back(line);
}


void Renderer::SubmitTriangle(const Transform& world, const Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
	RenderItem renderItem;
	renderItem.material.color = color;
	renderItem.material.enableLighting = false;
	renderItem.material.uvTransform = uvTransform;
	renderItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Triangle);
	renderItem.texture = texture;
	renderItem.layerMask = Layer_Object;
	renderItem.world = MakeAffineMatrix(world);

	//テクスチャが透明なときがあるためちょっとおかしいがいまはこれ。
	if (color.w < 1.0f) {
		renderItem.material.psoType = PSOType::Transparent;
		renderTransparentQueue_.push_back(renderItem);
		return;
	}

	renderItem.material.psoType = PSOType::Opaque;
	renderOpaqueQueue_.push_back(renderItem);
}


void Renderer::SubmitQuad(const Transform& world, const Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
	RenderItem renderItem;
	renderItem.material.color = color;
	renderItem.material.enableLighting = false;
	renderItem.material.uvTransform = uvTransform;
	renderItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Quad);
	renderItem.texture = texture;
	renderItem.layerMask = Layer_Object;
	renderItem.world = MakeAffineMatrix(world);

	//テクスチャが透明なときがあるためちょっとおかしいがいまはこれ。
	if (color.w < 1.0f) {
		renderItem.material.psoType = PSOType::Transparent;
		renderTransparentQueue_.push_back(renderItem);
		return;
	}

	renderItem.material.psoType = PSOType::Opaque;
	renderOpaqueQueue_.push_back(renderItem);
}

void Renderer::SubmitSphere(const Transform& world, const  Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
	RenderItem renderItem;
	renderItem.material.color = color;
	renderItem.material.enableLighting = false;
	renderItem.material.uvTransform = uvTransform;
	renderItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Sphere);
	renderItem.texture = texture;
	renderItem.layerMask = Layer_Object;
	renderItem.world = MakeAffineMatrix(world);

	//テクスチャが透明なときがあるためちょっとおかしいがいまはこれ。
	if (color.w < 1.0f) {
		renderItem.material.psoType = PSOType::Transparent;
		renderTransparentQueue_.push_back(renderItem);
		return;
	}

	renderItem.material.psoType = PSOType::Opaque;
	renderOpaqueQueue_.push_back(renderItem);
}

void Renderer::SubmitTunnel(const Transform& world) {
	RenderItem renderItem;
	renderItem.material.psoType = PSOType::SpiralTunnel;
	renderItem.material.enableLighting = false;
	renderItem.meshResource = assetsManager_->GetMeshManager()->GetMeshResource(MeshType::Tunnel);
	renderItem.texture = whiteTexture_;
	renderItem.layerMask = Layer_Object;
	renderItem.world = MakeAffineMatrix(world);


	renderOpaqueQueue_.push_back(renderItem);
}



void Renderer::ExecuteDrawCall(const RenderItem& item, const Matrix4x4& cameraMatrix, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
	TransformationMatrix* wvp = reinterpret_cast<TransformationMatrix*>(wvpConstantBuffer_[frame].Allocate(wvpCurrentIndex_));
	wvp->world = item.world;
	wvp->wvp = MatrixMath::Multiply(item.world, cameraMatrix);
	D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = wvpConstantBuffer_[frame].GetGPUAddress(wvpCurrentIndex_);
	wvpCurrentIndex_++;

	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootTransform, cbvAddress);
	MaterialData* material = reinterpret_cast<MaterialData*>(materialConstantBuffer_[frame].Allocate(materialCurrentIndex_));
	material->color = item.material.color;
	material->enableLighting = item.material.enableLighting;
	material->uvTransform = Make2DAffineMatrix(item.material.uvTransform);
	cbvAddress = materialConstantBuffer_[frame].GetGPUAddress(materialCurrentIndex_);
	materialCurrentIndex_++;
	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootMaterial, cbvAddress);

	//textureが指定されていない場合エラー
	assert(item.texture.handle.ptr != 0);

	commandList->SetGraphicsRootDescriptorTable(RootSlot::kRootTexture, item.texture.handle);
	commandList->IASetVertexBuffers(0, 1, &item.meshResource->vertexBufferView_);
	commandList->IASetIndexBuffer(&item.meshResource->indexBufferView_);

	//描画
	if (item.meshResource->indexResource_ != nullptr) {
		commandList->IASetIndexBuffer(&item.meshResource->indexBufferView_);
		commandList->DrawIndexedInstanced(item.meshResource->indexCount, 1, 0, 0, 0);
	} else {
		commandList->DrawInstanced(item.meshResource->indexCount, 1, 0, 0);
	}
}


void Renderer::ExecuteLineDrawCall(Camera* camera, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
	if (renderLineQueue_.empty()) {
		return;
	}

	commandList->SetPipelineState(psoManager_.GetPSO(PSOType::Line));
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_LINELIST);

	uint32_t vertexCount = static_cast<uint32_t>(renderLineQueue_.size()) * 2;

	//使用するバッファの位置
	LineVertex* vertices = lineVertexData_[frame];

	uint32_t vertexIndex = 0;
	for (const RenderLineItem& line : renderLineQueue_) {
		vertices[vertexIndex].position = line.start;
		vertices[vertexIndex].color = line.color;
		vertexIndex++;

		vertices[vertexIndex].position = line.end;
		vertices[vertexIndex].color = line.color;
		vertexIndex++;
	}

	D3D12_VERTEX_BUFFER_VIEW vbView{};

	vbView.BufferLocation = lineVertexResource_[frame]->GetGPUVirtualAddress();
	vbView.SizeInBytes = sizeof(LineVertex) * vertexIndex;
	vbView.StrideInBytes = sizeof(LineVertex);

	TransformationMatrix* wvp = reinterpret_cast<TransformationMatrix*>(wvpConstantBuffer_[frame].Allocate(wvpCurrentIndex_));
	wvp->world = MatrixMath::MakeIdentity4x4();
	wvp->wvp = camera->GetViewProjection3DMatrix();
	D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = wvpConstantBuffer_[frame].GetGPUAddress(wvpCurrentIndex_);
	wvpCurrentIndex_++;

	commandList->SetGraphicsRootConstantBufferView(RootSlot::kRootTransform, cbvAddress);
	commandList->IASetVertexBuffers(0, 1, &vbView);
	commandList->DrawInstanced(vertexCount, 1, 0, 0);


	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);//基本形はTRIANGLELISTなので直しておく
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