#include "Renderer.h"
#include <d3d12.h>
#include <algorithm>
#include <limits>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <json.hpp>
#include "externals/DirectXTex/d3dx12.h"

#include <NemoEngine/Tools/Debug/DebugUtility/DebugUtility.h>
#include <NemoEngine/Math/Math.h>
#include <NemoEngine/Assets/Model/Model.h>
#include <NemoEngine/Assets/Sprite/Sprite.h>
#include <NemoEngine/Graphics/Lighting/DirectionalLight/DirectionalLight.h>
#include "Core/Clock/Clock.h"

#include "Assets/AssetsManager/AssetsManager.h"
#include "Graphics/Shader/ShaderCompiler.h"
#include "Graphics/GraphicsDevice/GraphicsDevice.h"
#include <NemoEngine/Graphics/Camera/Camera.h>
#include <NemoEngine/Core/Logger/Logger.h>
#include <NemoEngine/Core/EngineSetting/EngineSetting.h>
#include <NemoEngine/Particle/ParticleEmitter.h>

#ifdef USE_IMGUI
#include "Tools/Debug/ImGuiManager/ImGuiManager.h"
#include <NemoEngine/Tools/Debug/ImGuiUtility/ImGuiUtility.h>
#endif // USE_IMGUI

//=================================
//初期化
//=================================

namespace NemoEngine {

	void Renderer::Initialize(GraphicsDevice* graphicsDevice, ShaderCompiler* shaderCompiler, AssetsManager* assetsManager, Clock* clock, WindowSize resolution, uint32_t frameCount) {
		Logger::Log("Renderer::SceneInitialize START\n");
		assert(frameCount >= 2);
#if defined(NEMO_DEV_TOOLS) && defined(USE_IMGUI)
		isDebugWindow_ = true;
#endif


		graphicsDevice_ = graphicsDevice;
		psoManager_.Initialize(graphicsDevice_->GetDevice(), shaderCompiler->GetContext());
		LoadSurfaces();
		debugWirePSO_ = psoManager_.GetHandle("Skeleton");
		sprite2DPSO_ = psoManager_.GetHandle("Sprite2D");
		modelNoUV2DPSO_ = psoManager_.GetHandle("ModelNoUV2D");
		particlePSO_ = psoManager_.GetHandle("Particle");
		particleAlphaPSO_ = psoManager_.GetHandle("Particle.Alpha");
		particleNoUVPSO_ = psoManager_.GetHandle("Particle.NoUV");
		particleNoUVAlphaPSO_ = psoManager_.GetHandle("Particle.NoUV.Alpha");
		beamPSO_ = psoManager_.GetHandle("Beam");
		assetsManager_ = assetsManager;
		clock_ = clock;

		//シーンテクスチャの生成
		scene3D_.Initialize(graphicsDevice, resolution);
		scene2D_.Initialize(graphicsDevice, resolution);
		composedSceneTexture_.Create(graphicsDevice->GetDevice(), resolution, graphicsDevice, false);
		for (auto& texture : postEffectTextures_) {
			texture.Create(graphicsDevice->GetDevice(), resolution, graphicsDevice, false);
		}

		frameBufferResource_.resize(frameCount);
		frameBufferData_.resize(frameCount);
		wvpConstantBuffer_.resize(frameCount);
		materialConstantBuffer_.resize(frameCount);
		shaderParameterConstantBuffer_.resize(frameCount);
		lineVertexResource_.resize(frameCount);
		lineVertexData_.resize(frameCount);
		lineVertexCapacity_.resize(frameCount);
		retiredLineVertexResources_.resize(frameCount);

		particleResource_.resize(frameCount);
		particleMapped_.resize(frameCount);
		particleSrvGPU_.resize(frameCount);
		particleUsed_.resize(frameCount);



		//WVP用のリソースをつくる
		for (uint32_t i = 0; i < frameCount; i++) {
			//フレームバッファ初期化
			frameBufferResource_[i] = graphicsDevice_->CreateBufferResource(sizeof(FrameBuffer));
			frameBufferResource_[i]->Map(0, nullptr, reinterpret_cast<void**>(&frameBufferData_[i]));
			*frameBufferData_[i] = {};

			// フレームごとにWVP行列用の定数バッファを生成する
			wvpConstantBuffer_[i].Initialize(graphicsDevice_, sizeof(TransformationMatrix), kDrawsPerPage);
			materialConstantBuffer_[i].Initialize(graphicsDevice_, sizeof(MaterialData), kDrawsPerPage);
			shaderParameterConstantBuffer_[i].Initialize(graphicsDevice_, Material::kShaderParameterBytes, kDrawsPerPage);
			uint32_t bufferSize = sizeof(LineVertex) * (kInitialLineDrawCapacity * 2);
			lineVertexResource_[i] = graphicsDevice_->CreateBufferResource(bufferSize);
			if (!lineVertexResource_[i] || FAILED(lineVertexResource_[i]->Map(0, nullptr, reinterpret_cast<void**>(&lineVertexData_[i])))) {
				Logger::Log("Failed to map line vertex buffer\n");
				lineVertexData_[i] = nullptr;
			}

			lineVertexCapacity_[i] = kInitialLineDrawCapacity * 2;


			//パーティクル用のバッファとSRVを確保
			particleResource_[i] = graphicsDevice_->CreateBufferResource(sizeof(ParticleForGPU) * kParticleCapacityPerFrame);

			if (!particleResource_[i] || FAILED(particleResource_[i]->Map(0, nullptr, reinterpret_cast<void**>(&particleMapped_[i])))) {
				Logger::Log("Failed to map particle buffer\n");
				particleMapped_[i] = nullptr;
				continue;
			}

			DescriptorAllocator* srvAllocator = graphicsDevice_->GetSRVAllocator();
			const uint32_t srvIndex = srvAllocator->Allocate();
			if (srvIndex == DescriptorAllocator::kInvalidIndex) {
				particleMapped_[i] = nullptr;
				continue;
			}

			const D3D12_CPU_DESCRIPTOR_HANDLE srvCPU = srvAllocator->GetCPUDescriptorHandle(srvIndex);
			particleSrvGPU_[i] = srvAllocator->GetGPUDescriptorHandle(srvIndex);

			D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
			srvDesc.Format = DXGI_FORMAT_UNKNOWN;
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
			srvDesc.Buffer.FirstElement = 0;
			srvDesc.Buffer.NumElements = kParticleCapacityPerFrame;
			srvDesc.Buffer.StructureByteStride = sizeof(ParticleForGPU);
			srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;

			graphicsDevice_->CreateShaderResourceView(particleResource_[i].Get(), &srvDesc, srvCPU);
		}

		resolution_ = resolution;

		Logger::Log("Renderer::SceneInitialize END\n");
	}

	void Renderer::Finalize() {
		scene3D_.Finalize();
		scene2D_.Finalize();
		composedSceneTexture_.Release();
		for (auto& texture : postEffectTextures_) {
			texture.Release();
		}

		postEffectQueue_.clear();
		surfaces_.clear();
		psoManager_.Reset();
		for (uint32_t i = 0; i < frameBufferResource_.size(); ++i) {
			wvpConstantBuffer_[i].Finalize();
			materialConstantBuffer_[i].Finalize();
			shaderParameterConstantBuffer_[i].Finalize();
			frameBufferResource_[i].Reset();
			frameBufferData_[i] = nullptr;
			lineVertexResource_[i].Reset();
			lineVertexData_[i] = nullptr;
			retiredLineVertexResources_[i].clear();
		}

		frameBufferResource_.clear();
		frameBufferData_.clear();
		wvpConstantBuffer_.clear();
		materialConstantBuffer_.clear();
		shaderParameterConstantBuffer_.clear();
		lineVertexResource_.clear();
		lineVertexData_.clear();
		lineVertexCapacity_.clear();
		retiredLineVertexResources_.clear();
		particleResource_.clear();
		particleMapped_.clear();
		particleSrvGPU_.clear();
		particleUsed_.clear();
		graphicsDevice_ = nullptr;
		assetsManager_ = nullptr;
		clock_ = nullptr;
		directionalLight_ = nullptr;
	}


	//=================================
	//実行処理
	//=================================

	void  Renderer::BeginFrame(ID3D12GraphicsCommandList* commandList) {
		(void)commandList;
		activeCameras_.clear();
		postEffectQueue_.clear();
		scene3D_.BeginFrame();
		scene2D_.BeginFrame();

	}


	void  Renderer::Render(FrameContext* currentFrame, D3D12_VIEWPORT* viewport, D3D12_RECT* scissorRect, D3D12_CPU_DESCRIPTOR_HANDLE* dsvHandle) {
		ID3D12GraphicsCommandList* commandList = currentFrame->commandList.Get();

		wvpConstantBuffer_[currentFrame->index].Reset();
		materialConstantBuffer_[currentFrame->index].Reset();
		shaderParameterConstantBuffer_[currentFrame->index].Reset();
		retiredLineVertexResources_[currentFrame->index].clear();
		particleUsed_[currentFrame->index] = 0;

		if (directionalLight_) {
			frameBufferData_[currentFrame->index]->directionalLight = {
				directionalLight_->color_, directionalLight_->direction_, directionalLight_->intensity_
			};
		}

		frameBufferData_[currentFrame->index]->time = clock_->GetTotalTime();
		//登録されたカメラに3dを描画する
		RenderTexture& sceneTexture = scene3D_.Render(currentFrame, activeCameras_, *this);
		//画面に重ねる2Dは、1フレームに1回だけ描画する。
		//2D専用のカメラ選択ルールを設けるまでは、最初に登録されたカメラの2D投影を使う
		scene2D_.Render(currentFrame, activeCameras_.empty() ? nullptr : activeCameras_.front(), *this);
		//3dと2dを合成
		Compose(currentFrame, RenderPostEffects(currentFrame, sceneTexture, false));


#if defined(NEMO_DEV_TOOLS) && defined(USE_IMGUI)

		gameViewSize_ = {};
		if (isDebugWindow_ && composedSceneTexture_.GetSRVGPU()->ptr != 0) {
			//ゲーム画面のように貼る
			if (ImGui::Begin("GameView", nullptr, ImGuiWindowFlags_NoBringToFrontOnFocus)) {
				const ImVec2 available = ImGui::GetContentRegionAvail();
				if (available.x > 0.0f && available.y > 0.0f) {
					const float aspect = static_cast<float>(resolution_.width) / resolution_.height;
					const ImVec2 size = ImGuiUtility::ImGuiCurrentWindowSizeFromAspect(aspect);
					const ImVec2 cursor = ImGui::GetCursorPos();
					ImGui::SetCursorPos({ cursor.x + (available.x - size.x) * 0.5f,
						cursor.y + (available.y - size.y) * 0.5f });
					ImGui::Image((ImTextureID)(composedSceneTexture_.GetSRVGPU()->ptr), size);
					if (ImGui::IsWindowHovered()) {
						const ImVec2 origin = ImGui::GetItemRectMin();
						const ImVec2 clientOrigin = ImGui::GetMainViewport()->Pos;
						gameViewOrigin_ = { origin.x - clientOrigin.x, origin.y - clientOrigin.y };
						gameViewSize_ = { size.x, size.y };
					}
				}
			}

			ImGui::End();
		}

#endif // NEMO_DEV_TOOLS && USE_IMGUI



		Present(currentFrame, viewport, scissorRect, dsvHandle);


		///===============ImGuiを描画===============

#ifdef USE_IMGUI
		ImGui::Render();
		if (ImGui::GetIO().BackendRendererUserData) {
			ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
		}
#endif // USE_IMGUI

	}





	void Renderer::SubmitPostEffect(const PostEffect& effect) {
		const PSOHandle pso = psoManager_.GetHandle(effect.pipelineName);
		if (!pso.IsValid() || !psoManager_.UsesRootSignature(pso, "PostEffect")) {
			Logger::Log("PostEffect requires a valid PSO with the PostEffect root signature: " + effect.pipelineName + "\n");
			return;
		}

		const PSOInfo info = psoManager_.GetPSOInfo(pso);
		if (!info.isInternalPass || info.depthWrite || info.blend) {
			Logger::Log("PostEffect requires screen rendering, disabled depth and opaque blending: " + effect.pipelineName + "\n");
			return;
		}

		const bool isOpaqueOnly = effect.pipelineName == "Fog" || effect.pipelineName == "DepthOfField";
		postEffectQueue_.push_back({pso, effect.parameters.GetShaderParameters(), isOpaqueOnly});
	}

	RenderTexture& Renderer::RenderPostEffects(FrameContext* frame, RenderTexture& sourceTexture, bool isOpaqueOnly) {
		RenderTexture& scene = scene3D_.GetTarget();
		if (std::none_of(postEffectQueue_.begin(), postEffectQueue_.end(), [isOpaqueOnly](const PostEffectItem& effect) { return effect.isOpaqueOnly == isOpaqueOnly; })) {
			return sourceTexture;
		}

		// 複数カメラの深度は投影行列が混在するため、対応するまでは加工しない。
		if (activeCameras_.size() != 1 || scene.GetDepthSRVGPU()->ptr == 0) {
			Logger::Log("PostEffect requires one camera and a readable scene depth texture\n");
			return sourceTexture;
		}

		for (auto& texture : postEffectTextures_) {
			if (texture.GetRTVCPU()->ptr == 0 || texture.GetSRVGPU()->ptr == 0) {
				Logger::Log("PostEffect render texture is unavailable\n");
				return sourceTexture;
			}
		}

		auto cameraParameters = wvpConstantBuffer_[frame->index].Allocate<Matrix4x4>();
		if (!cameraParameters.cpu) {
			return sourceTexture;
		}

		*cameraParameters.cpu = MatrixMath::Inverse(activeCameras_.front()->GetProjection3DMatrix());
		auto* commandList = frame->commandList.Get();
		scene.TransitionDepthToBarrier(D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, commandList);
		RenderTexture* source = &sourceTexture;
		size_t targetIndex = 0;
		if (source == &postEffectTextures_[0]) {
			targetIndex = 1;
		}

		for (const PostEffectItem& effect : postEffectQueue_) {
			if (effect.isOpaqueOnly != isOpaqueOnly) {
				continue;
			}

			auto parameters = shaderParameterConstantBuffer_[frame->index].Allocate<std::array<std::byte, Material::kShaderParameterBytes>>();
			if (!parameters.cpu) {
				break;
			}

			*parameters.cpu = effect.parameters;
			RenderTexture& target = postEffectTextures_[targetIndex];
			assert(source->GetResource() != target.GetResource());
			target.TransitionToBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET, commandList);
			commandList->RSSetViewports(1, target.GetViewport());
			commandList->RSSetScissorRects(1, target.GetScissorRect());
			commandList->OMSetRenderTargets(1, target.GetRTVCPU(), false, nullptr);
			commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
			commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature(effect.pso));
			commandList->SetPipelineState(psoManager_.GetPSO(effect.pso));
			commandList->SetGraphicsRootDescriptorTable(psoManager_.GetRootParameterIndex(effect.pso, "Source"), *source->GetSRVGPU());
			commandList->SetGraphicsRootDescriptorTable(psoManager_.GetRootParameterIndex(effect.pso, "Depth"), *scene.GetDepthSRVGPU());
			commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(effect.pso, "ShaderParameters"), parameters.gpu);
			commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(effect.pso, "Camera"), cameraParameters.gpu);
			commandList->DrawInstanced(3, 1, 0, 0);
			target.TransitionToBarrier(D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, commandList);
			source = &target;
			targetIndex = 1 - targetIndex;
		}

		scene.TransitionDepthToBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE, commandList);
		return *source;
	}

	void Renderer::Compose(FrameContext* frame, RenderTexture& sceneTexture) {
		if (!psoManager_.GetHandle("Composite").IsValid() ||
			composedSceneTexture_.GetRTVCPU()->ptr == 0 || composedSceneTexture_.GetSRVGPU()->ptr == 0 ||
			sceneTexture.GetSRVGPU()->ptr == 0 || scene2D_.GetTarget().GetSRVGPU()->ptr == 0) return;
		auto* commandList = frame->commandList.Get();
		composedSceneTexture_.TransitionToBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET, commandList);
		commandList->RSSetViewports(1, composedSceneTexture_.GetViewport());
		commandList->RSSetScissorRects(1, composedSceneTexture_.GetScissorRect());
		commandList->OMSetRenderTargets(1, composedSceneTexture_.GetRTVCPU(), false, nullptr);
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature("Composite"));
		commandList->SetPipelineState(psoManager_.GetPSO("Composite"));
		commandList->SetGraphicsRootDescriptorTable(psoManager_.GetRootParameterIndex("Composite", "Scene3D"), *sceneTexture.GetSRVGPU());
		commandList->SetGraphicsRootDescriptorTable(psoManager_.GetRootParameterIndex("Composite", "Scene2D"), *scene2D_.GetTarget().GetSRVGPU());
		commandList->DrawInstanced(3, 1, 0, 0);
		composedSceneTexture_.TransitionToBarrier(D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, commandList);
	}

	void Renderer::Present(FrameContext* frame, D3D12_VIEWPORT* viewport, D3D12_RECT* scissorRect, D3D12_CPU_DESCRIPTOR_HANDLE* dsvHandle) {
		auto* commandList = frame->commandList.Get();
		const float clearColor[] = { 0.1f, 0.25f, 0.5f, 1.0f };
		commandList->OMSetRenderTargets(1, &frame->rtvHandle, false, dsvHandle);
		commandList->ClearRenderTargetView(frame->rtvHandle, clearColor, 0, nullptr);
		commandList->ClearDepthStencilView(*dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
		commandList->RSSetViewports(1, viewport);
		commandList->RSSetScissorRects(1, scissorRect);
		if (!isDebugWindow_ && psoManager_.GetHandle("Present").IsValid() &&
			psoManager_.GetHandle("Composite").IsValid() && composedSceneTexture_.GetSRVGPU()->ptr != 0) {
			const float scale = (std::min)(viewport->Width / resolution_.width, viewport->Height / resolution_.height);
			D3D12_VIEWPORT fitted = *viewport;
			fitted.Width = resolution_.width * scale;
			fitted.Height = resolution_.height * scale;
			fitted.TopLeftX += (viewport->Width - fitted.Width) * 0.5f;
			fitted.TopLeftY += (viewport->Height - fitted.Height) * 0.5f;
			gameViewOrigin_ = { fitted.TopLeftX, fitted.TopLeftY };
			gameViewSize_ = { fitted.Width, fitted.Height };
			commandList->RSSetViewports(1, &fitted);
			commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
			commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature("Present"));
			commandList->SetPipelineState(psoManager_.GetPSO("Present"));
			commandList->SetGraphicsRootDescriptorTable(psoManager_.GetRootParameterIndex("Present", "Source"), *composedSceneTexture_.GetSRVGPU());
			commandList->DrawInstanced(3, 1, 0, 0);
		}
	}

	bool Renderer::MapGamePoint(const Vector2& clientPoint, Vector2& gamePoint) const {
		const Vector2 localPoint = clientPoint - gameViewOrigin_;
		if (localPoint.x < 0.0f || localPoint.y < 0.0f ||
			localPoint.x >= gameViewSize_.x || localPoint.y >= gameViewSize_.y) {
			return false;
		}

		gamePoint = { localPoint.x / gameViewSize_.x * resolution_.width,
			localPoint.y / gameViewSize_.y * resolution_.height };
		return true;
	}

	void Renderer::RenderOpaque(const std::vector<RenderItem>& queue, const Matrix4x4& cameraMatrix, FrameContext* currentFrame) {
		ID3D12GraphicsCommandList* commandList = currentFrame->commandList.Get();
		std::vector<const RenderItem*> sorted;
		sorted.reserve(queue.size());
		for (const RenderItem& item : queue) {
			sorted.push_back(&item);
		}

		std::stable_sort(sorted.begin(), sorted.end(), [](const RenderItem* a, const RenderItem* b) {
			return a->pso.index < b->pso.index;
		});
		PSOHandle currentPSO;
		for (const RenderItem* item : sorted) {
			if (item->pso != currentPSO) {
				currentPSO = item->pso;
				commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature(currentPSO));
				commandList->SetPipelineState(psoManager_.GetPSO(currentPSO));
				commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(currentPSO, "Frame"), frameBufferResource_[currentFrame->index]->GetGPUVirtualAddress());
			}

			ExecuteDrawCall(*item, cameraMatrix, commandList, currentFrame->index);
		}
	}

	void Renderer::RenderTransparent(const std::vector<RenderItem>& queue, Camera* camera, const Matrix4x4& cameraMatrix, FrameContext* currentFrame) {
		ID3D12GraphicsCommandList* commandList = currentFrame->commandList.Get();
		// 視線方向への奥行き(view-space depth)を事前計算してソートキーにする
		// comparator内で毎回GetWorldPositionを呼び直すとO(n log n)回分の冗長な計算になるため
		Vector3 cameraPos = camera->GetTransform().translate;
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

		PSOHandle currentPSO;

		// 透明のオブジェクトは順番重要
		// ソートの順を崩さないためPSO変更回数<描画順を優先
		for (const auto& [depth, itemPtr] : sortKeys) {
			const RenderItem& renderItem = *itemPtr;
			if (renderItem.pso != currentPSO) {
				currentPSO = renderItem.pso;
				commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature(currentPSO));
				commandList->SetPipelineState(psoManager_.GetPSO(currentPSO));
				commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(currentPSO, "Frame"), frameBufferResource_[currentFrame->index]->GetGPUVirtualAddress());
			}

			ExecuteDrawCall(renderItem, cameraMatrix, commandList, currentFrame->index);
		}
	}

	void Renderer::Render2DItems(const std::vector<RenderItem>& queue, const Matrix4x4& cameraMatrix, FrameContext* currentFrame) {
		ID3D12GraphicsCommandList* commandList = currentFrame->commandList.Get();
		PSOHandle current2DPSO;

		// 2Dは奥行きではなく、Submitされた順番を重ね順として扱う。
		// SceneManagerが最後に送るフェードは、常に画面の最前面へ描画される。
		for (const RenderItem& renderItem : queue) {
			const PSOHandle next2DPSO = renderItem.meshResource->vertexLayout_ == VertexLayout::PositionNormal
				? modelNoUV2DPSO_ : sprite2DPSO_;
			if (!next2DPSO.IsValid()) {
				continue;
			}

			if (next2DPSO != current2DPSO) {
				current2DPSO = next2DPSO;
				commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature(current2DPSO));
				commandList->SetPipelineState(psoManager_.GetPSO(current2DPSO));
			}

			Execute2DDrawCall(renderItem, current2DPSO, cameraMatrix, commandList, currentFrame->index);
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


	void Renderer::LoadSurfaces() {
		namespace fs = std::filesystem;
		using nlohmann::json;
		const fs::path directory = "Resources/Surfaces";
		if (!fs::exists(directory)) {
			return;
		}

		const auto readString = [](const json& object, const char* key) -> std::string {
			const json::const_iterator field = object.find(key);
			if (field != object.end() && field->is_string()) {
				return field->get<std::string>();
			}

			return {};
		};
		const std::unordered_map<std::string, AlphaMode> alphaModes{
			{"opaque", AlphaMode::kOpaque}, {"masked", AlphaMode::kMasked}, {"blend", AlphaMode::kBlend}
		};
		const std::unordered_map<std::string, BlendMode> blendModes{
			{"normal", BlendMode::kNormal}, {"add", BlendMode::kAdd}, {"subtract", BlendMode::kSubtract},
			{"multiply", BlendMode::kMultiply}, {"screen", BlendMode::kScreen}
		};
		const std::unordered_map<std::string, VertexLayout> layouts{
			{"Object3D", VertexLayout::PositionUVNormal}, {"PositionNormal", VertexLayout::PositionNormal}
		};

		for (const fs::directory_entry& file : fs::recursive_directory_iterator(directory)) {
			if (!file.is_regular_file() || !file.path().filename().string().ends_with(".surface.json")) {
				continue;
			}

			std::ifstream input(file.path());
			const json root = json::parse(input, nullptr, false);
			const std::string id = readString(root, "id");
			const std::unordered_map<std::string, AlphaMode>::const_iterator defaultAlpha = alphaModes.find(readString(root, "defaultAlpha"));
			const json::const_iterator definitions = root.find("variants");
			if (id.empty() || defaultAlpha == alphaModes.end() || definitions == root.end() ||
				!definitions->is_array() || definitions->empty() || surfaces_.contains(id)) {
				Logger::Log("Invalid or duplicate Surface definition: " + file.path().string() + "\n");
				continue;
			}

			std::vector<Surface::Variant> variants;
			for (const json& definition : *definitions) {
				const std::unordered_map<std::string, VertexLayout>::const_iterator layout = layouts.find(readString(definition, "layout"));
				const std::unordered_map<std::string, AlphaMode>::const_iterator alpha = alphaModes.find(readString(definition, "alpha"));
				const std::unordered_map<std::string, BlendMode>::const_iterator blend = blendModes.find(readString(definition, "blend"));
				const PSOHandle pso = psoManager_.GetHandle(readString(definition, "pso"));
				if (layout == layouts.end() || alpha == alphaModes.end() || blend == blendModes.end() || !pso.IsValid()) {
					break;
				}

				const PSOInfo info = psoManager_.GetPSOInfo(pso);
				if (!psoManager_.UsesRootSignature(pso, "Default3D") || info.isInternalPass) {
					break;
				}

				if (!info.hasTriangleMeshInput || info.vertexLayout != layout->second) {
					break;
				}

				const bool isTransparent = alpha->second == AlphaMode::kBlend;
				if (info.isTransparent != isTransparent || info.blend != isTransparent || info.blendMode != blend->second) {
					break;
				}

				bool isDuplicate = false;
				for (const Surface::Variant& variant : variants) {
					if (variant.layout == layout->second && variant.alpha == alpha->second && variant.blend == blend->second) {
						isDuplicate = true;
						break;
					}
				}

				if (isDuplicate) {
					break;
				}

				variants.push_back({ layout->second, alpha->second, blend->second, pso });
			}

			if (variants.size() != definitions->size()) {
				Logger::Log("Incompatible Surface variants: " + file.path().string() + "\n");
				continue;
			}

			// 各レイアウトには既定のアルファモードが必要で、各モードはNormalにフォールバックする。
			const auto hasNormal = [&](VertexLayout layout, AlphaMode alpha) {
				for (const Surface::Variant& variant : variants) {
					if (variant.layout == layout && variant.alpha == alpha && variant.blend == BlendMode::kNormal) {
						return true;
					}
				}

				return false;
			};
			bool hasMissingDefault = false;
			for (const Surface::Variant& variant : variants) {
				if (!hasNormal(variant.layout, defaultAlpha->second) || !hasNormal(variant.layout, variant.alpha)) {
					hasMissingDefault = true;
					break;
				}
			}

			if (hasMissingDefault) {
				Logger::Log("Missing Surface default: " + file.path().string() + "\n");
				continue;
			}

			surfaces_.emplace(id, Surface(defaultAlpha->second, std::move(variants)));
		}
	}

	bool Renderer::Resolve3DSurface(RenderItem& item) const {
		const VertexLayout layout = item.meshResource->vertexLayout_;
		const std::string& id = item.material.GetSurfaceId();
		const std::unordered_map<std::string, Surface>::const_iterator found = surfaces_.find(id);
		if (found == surfaces_.end()) {
			Logger::Log("Unknown Surface ID: " + id + "\n");
			return false;
		}

		item.pso = found->second.ResolvePSO(layout, item.material.alphaMode, item.material.blendMode);
		if (!item.pso.IsValid()) {
			Logger::Log("Surface " + id + " does not support this vertex layout\n");
		}

		return item.pso.IsValid();
	}

	//=================================
	//モデル
	//=================================

	void Renderer::Submit(Model& model, const Transform& transform) {
		for (const SubMesh& subMesh : model.subMeshes_) {
			RenderItem modelItem;
			modelItem.meshResource = subMesh.meshHandle.GetHandle();
			modelItem.material = subMesh.material;
			modelItem.texture = subMesh.texture;
			modelItem.world = MakeAffineMatrix(transform);
			if (!Resolve3DSurface(modelItem)) {
				continue;
			}

			scene3D_.Submit(modelItem, psoManager_.GetPSOInfo(modelItem.pso).isTransparent);
		}
	}

	//本来は専用Viewport用意するべきらしいが現状はAxisくらいなのでこれで十分
	//必要になったら追加
	void Renderer::Submit2D(Model& model, Transform& transform) {
		for (const SubMesh& subMesh : model.subMeshes_) {
			RenderItem model2DItem;
			model2DItem.meshResource = subMesh.meshHandle.GetHandle();
			model2DItem.material = subMesh.material;
			model2DItem.texture = subMesh.texture;
			model2DItem.world = MakeFlipYMatrix() * MakeAffineMatrix(transform);
			scene2D_.Submit(model2DItem);
		}
	}


	void Renderer::Submit(Model& model, const Matrix4x4& world, RenderDimension dimension) {
		for (const SubMesh& subMesh : model.subMeshes_) {
			RenderItem modelItem;
			modelItem.meshResource = subMesh.meshHandle.GetHandle();
			modelItem.material = subMesh.material;
			modelItem.texture = subMesh.texture;
			modelItem.world = dimension == RenderDimension::Render2D ? MakeFlipYMatrix() * world : world;
			if (dimension == RenderDimension::Render2D) {
				scene2D_.Submit(modelItem);
			} else if (dimension == RenderDimension::Render3D) {
				if (!Resolve3DSurface(modelItem)) {
					continue;
				}

				scene3D_.Submit(modelItem, psoManager_.GetPSOInfo(modelItem.pso).isTransparent);
			}
		}
	}


	void Renderer::SubmitEmitter(ParticleEmitter& emitter, const Vector3* billboardOrigin) {
		RenderParticleItem particleItem;
		particleItem.model = emitter.GetModel();
		if (!particleItem.model.HasVisual()) {
			particleItem.model = assetsManager_->CreatePrimitiveModel(PrimitiveType::Quad);
		}

		particleItem.billboard = emitter.IsBillboard();
		particleItem.isFacingCenter = emitter.motion.isFacingCenter;
		particleItem.emitterPosition = emitter.GetTransform().translate;
		if (billboardOrigin) {
			particleItem.billboardOrigin = *billboardOrigin;
		}
		particleItem.blendMode = emitter.blendMode;
		particleItem.instances.reserve(emitter.GetParticles().size());
		for (const Particle& particle : emitter.GetParticles()) {
			ParticleRenderInstance particleInstance;
			particleInstance.transform = particle.GetTransform();
			particleInstance.color = particle.GetColor();
			particleItem.instances.push_back(particleInstance);
		}

		scene3D_.SubmitEmitter(particleItem);
	}

	//=================================
	//スプライト
	//=================================

	void Renderer::Submit(Sprite& sprite, const Transform2D& transform) {
		if (!sprite.HasVisual()) {
			return;
		}

		RenderItem spriteItem;
		spriteItem.meshResource = assetsManager_->GetMeshManager()->GetMeshHandle(PrimitiveType::Quad).GetHandle();
		spriteItem.material = sprite.material_;
		spriteItem.texture = *sprite.texture_;
		spriteItem.uvTransformOverride = Make2DAffineMatrix(sprite.material_.uvTransform) * sprite.MakeTextureUVTransform();
		const Vector2 anchor = sprite.GetAnchorPoint();
		const Matrix4x4 anchorOffset = MakeTranslateMatrix({ 0.5f - anchor.x, 0.5f - anchor.y, 0.0f });
		spriteItem.world = MakeFlipYMatrix() * anchorOffset * Make2DAffineMatrix(transform);
		scene2D_.Submit(spriteItem);
	}



	void  Renderer::Submit(Sprite& sprite, const Matrix4x4& world, RenderDimension dimension) {
		if (!sprite.HasVisual()) {
			return;
		}

		RenderItem spriteItem;
		spriteItem.meshResource = assetsManager_->GetMeshManager()->GetMeshHandle(PrimitiveType::Quad).GetHandle();
		spriteItem.material = sprite.material_;
		spriteItem.texture = *sprite.texture_;
		spriteItem.uvTransformOverride = Make2DAffineMatrix(sprite.material_.uvTransform) * sprite.MakeTextureUVTransform();
		const Vector2 anchor = sprite.GetAnchorPoint();

		switch (dimension) {
			case RenderDimension::Render2D:
			spriteItem.world = MakeFlipYMatrix() *
				MakeTranslateMatrix({ 0.5f - anchor.x, 0.5f - anchor.y, 0.0f }) * world;
			scene2D_.Submit(spriteItem);
			break;
			case RenderDimension::Render3D:
			spriteItem.world = MakeTranslateMatrix({ 0.5f - anchor.x, anchor.y - 0.5f, 0.0f }) * world;
			if (!Resolve3DSurface(spriteItem)) {
				return;
			}

			scene3D_.Submit(spriteItem, psoManager_.GetPSOInfo(spriteItem.pso).isTransparent);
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
		scene3D_.SubmitLine(line);
	}

	void Renderer::SubmitBeam(const Beam& beam) {
		const auto finite = [](const Vector3& value) {
			return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
		};
		if (!finite(beam.start) || !finite(beam.end) || !std::isfinite(beam.width) || beam.width <= 0.0f ||
			!std::isfinite(beam.intensity) || beam.intensity < 0.0f || !std::isfinite(beam.scrollSpeed) ||
			!finite({ beam.color.x, beam.color.y, beam.color.z }) || !std::isfinite(beam.color.w)) {
			Logger::Log("Invalid beam parameters\n");
			return;
		}

		const float lengthSq = Vector3Math::LengthSq(beam.end - beam.start);
		if (!std::isfinite(lengthSq) || lengthSq < 0.000001f) {
			return;
		}

		scene3D_.SubmitBeam(beam);
	}

	void Renderer::ExecuteBeamDrawCall(const Beam& beam, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
		if (!beamPSO_.IsValid()) {
			return;
		}

		const Vector3 delta = beam.end - beam.start;
		const float length = Vector3Math::Length(delta);
		const Vector3 direction = delta / length;
		const Vector3 center = beam.start + delta * 0.5f;
		Vector3 side = Vector3Math::Cross(direction, camera.GetTransform().translate - center);
		if (Vector3Math::LengthSq(side) < 0.0001f) {
			side = Vector3Math::Cross(direction, camera.GetAxis().up);
		}

		if (Vector3Math::LengthSq(side) < 0.0001f) {
			side = Vector3Math::Cross(direction, camera.GetAxis().right);
		}

		side = Vector3Math::Normalize(side);
		assert(std::abs(Vector3Math::Dot(direction, side)) < 0.001f);
		assert(std::abs(Vector3Math::LengthSq(side) - 1.0f) < 0.001f);

		RenderItem item;
		item.meshResource = assetsManager_->GetMeshManager()->GetMeshHandle(PrimitiveType::Quad).GetHandle();
		item.texture = assetsManager_->GetTextureLoader()->GetWhite1x1Texture();
		item.pso = beamPSO_;
		item.material.color = beam.color;
		item.material.enableLighting = false;
		item.world = MatrixMath::MakeIdentity4x4();
		const auto setRow = [&](int row, const Vector3& value) {
			item.world.m[row][0] = value.x;
			item.world.m[row][1] = value.y;
			item.world.m[row][2] = value.z;
		};
		setRow(0, direction * length);
		setRow(1, side * beam.width);
		setRow(2, Vector3Math::Cross(direction, side));
		setRow(3, center);

		struct BeamParameters {
			float intensity;
			float scrollSpeed;
			float length;
			float endpoint;
		};
		static_assert(sizeof(BeamParameters) == 16);
		BeamParameters parameters{ beam.intensity, beam.scrollSpeed, length, 0.0f };
		item.material.SetShaderParameters(parameters);
		commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature(beamPSO_));
		commandList->SetPipelineState(psoManager_.GetPSO(beamPSO_));
		commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(beamPSO_, "Frame"), frameBufferResource_[frame]->GetGPUVirtualAddress());
		ExecuteDrawCall(item, camera.GetViewProjection3DMatrix(), commandList, frame);

		parameters.endpoint = 1.0f;
		item.material.SetShaderParameters(parameters);
		const float capSize = beam.width * 1.4f;
		const Matrix4x4 cap = MakeScaleMatrix({ capSize, capSize, 1.0f }) * MakeRotateMatrix(camera.GetTransform().rotation);
		for (const Vector3& position : { beam.start, beam.end }) {
			item.world = cap * MakeTranslateMatrix(position);
			ExecuteDrawCall(item, camera.GetViewProjection3DMatrix(), commandList, frame);
		}
	}


	void Renderer::ExecuteDrawCall(const RenderItem& item, const Matrix4x4& cameraMatrix, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
		const PSOHandle pso = item.pso;
		assert(psoManager_.GetPSOInfo(pso).vertexLayout == item.meshResource->vertexLayout_);
		auto wvp = wvpConstantBuffer_[frame].Allocate<TransformationMatrix>();
		if (!wvp.cpu) {
			return;
		}

		wvp.cpu->world = item.world;
		wvp.cpu->wvp = MatrixMath::Multiply(item.world, cameraMatrix);

		commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(pso, "Transform"), wvp.gpu);
		auto material = materialConstantBuffer_[frame].Allocate<MaterialData>();
		if (!material.cpu) {
			return;
		}

		material.cpu->color = item.material.color;
		material.cpu->enableLighting = item.material.enableLighting;
		material.cpu->uvTransform = item.uvTransformOverride.value_or(Make2DAffineMatrix(item.material.uvTransform));
		commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(pso, "Material"), material.gpu);
		auto shaderParameters = shaderParameterConstantBuffer_[frame].Allocate<std::array<std::byte, Material::kShaderParameterBytes>>();
		if (!shaderParameters.cpu) {
			return;
		}

		*shaderParameters.cpu = item.material.GetShaderParameters();
		commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(pso, "ShaderParameters"), shaderParameters.gpu);

		//textureが指定されていない場合エラー
		assert(item.texture.handle.ptr != 0);

		commandList->SetGraphicsRootDescriptorTable(psoManager_.GetRootParameterIndex(pso, "Texture"), item.texture.handle);
		DrawMesh(item, commandList);
	}

	void Renderer::ExecuteParticleDrawCall(const RenderParticleItem& item, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
		if (!particleMapped_[frame]) {
			return;
		}

		std::vector<ParticleForGPU> gpuInstances;
		gpuInstances.reserve(item.instances.size());

		const Matrix4x4 billboardMatrix = MakeRotateMatrix(camera.GetTransform().rotation);
		const auto orientPosition = [&](const Vector3& position) {
			if (!item.billboardOrigin) {
				return position;
			}

			const Vector3& origin = *item.billboardOrigin;
			return origin + QuaternionMath::RotateVector(camera.GetTransform().rotation, position - origin);
		};
		const Vector3 cameraRight{ billboardMatrix.m[0][0], billboardMatrix.m[0][1], billboardMatrix.m[0][2] };
		const Vector3 cameraUp{ billboardMatrix.m[1][0], billboardMatrix.m[1][1], billboardMatrix.m[1][2] };

		for (const ParticleRenderInstance& instance : item.instances) {
			ParticleForGPU gpuInstance;

			Matrix4x4 rotateMatrix = MakeRotateMatrix(instance.transform.rotation);
			if (item.billboard) {
				if (item.isFacingCenter) {
					const Vector3 direction = orientPosition(item.emitterPosition) - orientPosition(instance.transform.translate);
					const float right = Vector3Math::Dot(direction, cameraRight);
					const float up = Vector3Math::Dot(direction, cameraUp);
					if (right * right + up * up > 0.000001f) {
						rotateMatrix = MakeRotateMatrix(QuaternionMath::RotateZ(std::atan2(-right, up)));
					}
				}

				rotateMatrix = rotateMatrix * billboardMatrix;
			} else if (item.billboardOrigin) {
				rotateMatrix = rotateMatrix * billboardMatrix;
			}

			gpuInstance.world = MakeScaleMatrix(instance.transform.scale) * rotateMatrix * MakeTranslateMatrix(orientPosition(instance.transform.translate));
			gpuInstance.wvp = MatrixMath::Multiply(gpuInstance.world, camera.GetViewProjection3DMatrix());
			gpuInstance.color = instance.color;
			gpuInstances.push_back(gpuInstance);
		}

		if (item.blendMode == BlendMode::kNormal) {
			const auto& view = camera.GetViewMatrix();
			const auto depth = [&](const ParticleForGPU& particle) {
				const auto& m = particle.world.m;
				return m[3][0] * view.m[0][2] + m[3][1] * view.m[1][2] + m[3][2] * view.m[2][2];
			};
			std::stable_sort(gpuInstances.begin(), gpuInstances.end(),
				[&](const auto& a, const auto& b) { return depth(a) > depth(b); });
		}

		const uint32_t instanceCount = static_cast<uint32_t>(gpuInstances.size());
		if (instanceCount == 0) {
			return;
		}

		const uint32_t firstParticle = particleUsed_[frame];
		if (instanceCount > kParticleCapacityPerFrame - firstParticle) {
			Logger::Log("Particle buffer capacity exceeded; skipping draw\n");
			return;
		}

		std::memcpy(particleMapped_[frame] + firstParticle, gpuInstances.data(), sizeof(ParticleForGPU) * instanceCount);

		particleUsed_[frame] += instanceCount;

		const PSOHandle uvPSO = item.blendMode == BlendMode::kNormal ? particleAlphaPSO_ : particlePSO_;
		const PSOHandle noUVPSO = item.blendMode == BlendMode::kNormal ? particleNoUVAlphaPSO_ : particleNoUVPSO_;


		for (const SubMesh& subMesh : item.model.subMeshes_) {
			const MeshResource* mesh = subMesh.meshHandle.GetHandle();
			const PSOHandle pso = mesh->vertexLayout_ == VertexLayout::PositionNormal ? noUVPSO : uvPSO;
			if (!pso.IsValid()) {
				continue;
			}

			commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature(pso));
			commandList->SetPipelineState(psoManager_.GetPSO(pso));
			commandList->SetGraphicsRootDescriptorTable(psoManager_.GetRootParameterIndex(pso, "ParticleForGPU"), particleSrvGPU_[frame]);
			commandList->SetGraphicsRoot32BitConstant(psoManager_.GetRootParameterIndex(pso, "ParticleStart"), firstParticle, 0);
			auto material = materialConstantBuffer_[frame].Allocate<MaterialData>();
			if (!material.cpu) {
				continue;
			}

			material.cpu->color = subMesh.material.color;
			material.cpu->enableLighting = subMesh.material.enableLighting;
			material.cpu->uvTransform = Make2DAffineMatrix(subMesh.material.uvTransform);
			commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(pso, "Material"), material.gpu);

			const auto texture = pso == noUVPSO
				? assetsManager_->GetTextureLoader()->GetWhite1x1Texture() : subMesh.texture;
			assert(texture.handle.ptr != 0);
			commandList->SetGraphicsRootDescriptorTable(psoManager_.GetRootParameterIndex(pso, "Texture"), texture.handle);
			commandList->IASetVertexBuffers(0, 1, &mesh->vertexBufferView_);

			//描画
			if (mesh->indexResource_ != nullptr) {
				commandList->IASetIndexBuffer(&mesh->indexBufferView_);
				commandList->DrawIndexedInstanced(mesh->indexCount, instanceCount, 0, 0, 0);
			} else {
				commandList->DrawInstanced(mesh->indexCount, instanceCount, 0, 0);
			}
		}
	}

	void Renderer::SubmitDebugWire(Model& model, const Transform& transform) {
		if (!debugWirePSO_.IsValid()) {
			return;
		}

		for (const SubMesh& subMesh : model.subMeshes_) {
			if (subMesh.meshHandle.GetVertexLayout() != VertexLayout::PositionUVNormal) {
				Logger::Log("Debug wire drawing requires a UV mesh\n");
				continue;
			}

			RenderItem item;
			item.meshResource = subMesh.meshHandle.GetHandle();
			item.material = subMesh.material;
			item.texture = subMesh.texture;
			item.world = MakeAffineMatrix(transform);
			item.pso = debugWirePSO_;
			scene3D_.Submit(item, true);
		}
	}

	void Renderer::Execute2DDrawCall(const RenderItem& item, PSOHandle scene2DPSO, const Matrix4x4& cameraMatrix, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
		static_assert(sizeof(Scene2DTransformData) <= sizeof(TransformationMatrix));
		static_assert(sizeof(Scene2DMaterialData) <= sizeof(MaterialData));
		assert(psoManager_.GetPSOInfo(scene2DPSO).vertexLayout == item.meshResource->vertexLayout_);
		auto transform = wvpConstantBuffer_[frame].Allocate<Scene2DTransformData>();
		if (!transform.cpu) {
			return;
		}

		transform.cpu->wvp = MatrixMath::Multiply(item.world, cameraMatrix);
		commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(scene2DPSO, "Transform"), transform.gpu);

		auto material = materialConstantBuffer_[frame].Allocate<Scene2DMaterialData>();
		if (!material.cpu) {
			return;
		}

		material.cpu->color = item.material.color;
		material.cpu->uvTransform = item.uvTransformOverride.value_or(Make2DAffineMatrix(item.material.uvTransform));
		commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex(scene2DPSO, "Material"), material.gpu);

		assert(item.texture.handle.ptr != 0);
		commandList->SetGraphicsRootDescriptorTable(psoManager_.GetRootParameterIndex(scene2DPSO, "Texture"), item.texture.handle);
		DrawMesh(item, commandList);
	}

	void Renderer::DrawMesh(const RenderItem& item, ID3D12GraphicsCommandList* commandList) {
		commandList->IASetVertexBuffers(0, 1, &item.meshResource->vertexBufferView_);

		//描画
		if (item.meshResource->indexResource_ != nullptr) {
			commandList->IASetIndexBuffer(&item.meshResource->indexBufferView_);
			commandList->DrawIndexedInstanced(item.meshResource->indexCount, 1, 0, 0, 0);
		} else {
			commandList->DrawInstanced(item.meshResource->indexCount, 1, 0, 0);
		}
	}


	void Renderer::ExecuteLineDrawCall(const std::vector<RenderLineItem>& lines, Camera* camera, ID3D12GraphicsCommandList* commandList, uint32_t frame) {
		if (lines.empty() || !psoManager_.GetHandle("Line").IsValid()) {
			return;
		}

		commandList->SetGraphicsRootSignature(psoManager_.GetRootSignature("Line"));
		commandList->SetPipelineState(psoManager_.GetPSO("Line"));
		commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex("Line", "Frame"), frameBufferResource_[frame]->GetGPUVirtualAddress());
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_LINELIST);

		if (lines.size() > (std::numeric_limits<UINT>::max)() / 2) {
			Logger::Log("Too many lines for DrawInstanced\n");
			return;
		}

		const UINT vertexCount = static_cast<UINT>(lines.size() * 2);
		if (!EnsureLineVertexCapacity(frame, vertexCount)) {
			return;
		}

		//使用するバッファの位置
		LineVertex* vertices = lineVertexData_[frame];

		uint32_t vertexIndex = 0;
		for (const RenderLineItem& line : lines) {
			vertices[vertexIndex].position = line.start;
			vertices[vertexIndex].color = line.color;
			vertexIndex++;

			vertices[vertexIndex].position = line.end;
			vertices[vertexIndex].color = line.color;
			vertexIndex++;
		}

		D3D12_VERTEX_BUFFER_VIEW vbView{};

		vbView.BufferLocation = lineVertexResource_[frame]->GetGPUVirtualAddress();
		vbView.SizeInBytes = static_cast<UINT>(sizeof(LineVertex) * vertexIndex);
		vbView.StrideInBytes = sizeof(LineVertex);

		auto wvp = wvpConstantBuffer_[frame].Allocate<TransformationMatrix>();
		if (!wvp.cpu) {
			return;
		}

		wvp.cpu->world = MatrixMath::MakeIdentity4x4();
		wvp.cpu->wvp = camera->GetViewProjection3DMatrix();

		commandList->SetGraphicsRootConstantBufferView(psoManager_.GetRootParameterIndex("Line", "Transform"), wvp.gpu);
		commandList->IASetVertexBuffers(0, 1, &vbView);
		commandList->DrawInstanced(vertexCount, 1, 0, 0);


		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);//基本形はTRIANGLELISTなので直しておく
	}

	//=================================
	//コンスタントバッファ定義
	//=================================


	void  Renderer::ConstantBufferPool::Initialize(GraphicsDevice* graphicsDevice, uint32_t elementSize, uint32_t maxCount) {
		if (!graphicsDevice || elementSize == 0 || maxCount == 0 || elementSize > (std::numeric_limits<uint32_t>::max)() - 255) {
			Logger::Log("Invalid constant buffer pool configuration\n");
			return;
		}

		graphicsDevice_ = graphicsDevice;
		elementSize_ = elementSize;
		pageCapacity_ = maxCount;

		// 256バイトアライン（DX12ルール）
		stride_ = (elementSize + 255) & ~255;
		AddPage();
	}

	bool Renderer::ConstantBufferPool::AddPage() {
		Page page;
		page.buffer = graphicsDevice_->CreateBufferResource(static_cast<size_t>(stride_) * pageCapacity_);
		if (!page.buffer || FAILED(page.buffer->Map(0, nullptr, reinterpret_cast<void**>(&page.mapped)))) {
			Logger::Log("Failed to map constant buffer page\n");
			return false;
		}

		pages_.push_back(std::move(page));
		return true;
	}

	void Renderer::ConstantBufferPool::Finalize() {
		pages_.clear();
		graphicsDevice_ = nullptr;
		elementSize_ = 0;
		pageCapacity_ = 0;
		stride_ = 0;
		currentIndex_ = 0;
	}

	bool Renderer::EnsureLineVertexCapacity(uint32_t frame, size_t vertexCount) {
		if (vertexCount <= lineVertexCapacity_[frame] && lineVertexData_[frame]) {
			return true;
		}

		if (vertexCount > (std::numeric_limits<UINT>::max)() / sizeof(LineVertex)) {
			Logger::Log("Line vertex buffer exceeds D3D12 vertex view size\n");
			return false;
		}

		const size_t maxVertices = (std::numeric_limits<UINT>::max)() / sizeof(LineVertex);
		const size_t capacity = (std::min)(maxVertices, (std::max)(vertexCount, lineVertexCapacity_[frame] * 2));
		auto newBuffer = graphicsDevice_->CreateBufferResource(capacity * sizeof(LineVertex));
		LineVertex* newData = nullptr;
		if (!newBuffer || FAILED(newBuffer->Map(0, nullptr, reinterpret_cast<void**>(&newData)))) {
			Logger::Log("Failed to map expanded line vertex buffer\n");
			return false;
		}

		// 同じフレーム中に記録済みの描画命令が旧バッファを参照するため保持する。
		retiredLineVertexResources_[frame].push_back(std::move(lineVertexResource_[frame]));
		lineVertexResource_[frame] = std::move(newBuffer);
		lineVertexData_[frame] = newData;
		lineVertexCapacity_[frame] = capacity;
		return true;
	}


} // namespace NemoEngine
