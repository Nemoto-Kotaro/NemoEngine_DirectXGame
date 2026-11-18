#pragma once
#include <d3d12.h>
#include <vector>
#include <array>
#include <cstdint>

#include "Graphics/RenderTexture/RenderTexture.h"
#include "Graphics/PipelineState/PipelineState.h"
#include "Graphics/Frame/FrameContext.h"
#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <NemoEngine/Core/Logger/Logger.h>
#include <NemoEngine/Core/EngineSetting/EngineSetting.h>
#include <NemoEngine/Graphics/Render/RenderType.h>
#include <NemoEngine/Graphics/Surface/Surface.h>
#include <NemoEngine/Graphics/PostEffect/PostEffect.h>
#include "Graphics/Renderer/ShaderData.h"
#include "Graphics/Renderer/Scene2DShaderData.h"
#include "Graphics/Renderer/RenderItem.h"
#include "Graphics/Renderer/Scene3DPipeline.h"
#include "Graphics/Renderer/Scene2DPipeline.h"
#include <cassert>

namespace NemoEngine {

class ShaderCompiler;
class GraphicsDevice;
class AssetsManager;
class Clock;
class Model;
class ModelResource;
class Sprite;
class SpriteResource;
class DirectionalLight;
class Camera;
class Surface;
class ParticleEmitter;


class Renderer {
private:
	friend class Scene3DPipeline;
	friend class Scene2DPipeline;

public:
	class ConstantBufferPool {
	public:
		template<class T>
		struct Allocation {
			T* cpu;
			D3D12_GPU_VIRTUAL_ADDRESS gpu;
		};

		void Initialize(GraphicsDevice* graphicsDevice, uint32_t elementSize, uint32_t maxCount);
		void Finalize();
		template<class T>
		Allocation<T> Allocate();

		void Reset() { currentIndex_ = 0;};
	private:
		struct Page {
			Microsoft::WRL::ComPtr<ID3D12Resource> buffer;
			uint8_t* mapped = nullptr;
		};
		bool AddPage();
		GraphicsDevice* graphicsDevice_ = nullptr;
		std::vector<Page> pages_;
		uint32_t elementSize_ = 0;
		uint32_t pageCapacity_ = 0;
		uint32_t stride_ = 0;   // 256アライン済みサイズ
		size_t currentIndex_ = 0;
	};

public:

	void Initialize(GraphicsDevice* graphicsDevice, ShaderCompiler* shaderCompiler, AssetsManager* assetsManager, Clock* clock, WindowSize resolution, uint32_t frameCount);
	void Finalize();

	void BeginFrame(ID3D12GraphicsCommandList* commandList);
	void Render(FrameContext* cureentFrame, D3D12_VIEWPORT* viewport, D3D12_RECT* scissorRect, D3D12_CPU_DESCRIPTOR_HANDLE* dsvHandle);


	void SetCamera(Camera* camera);

	void SetLight(DirectionalLight& light);
	void Submit(Model& model, const Transform& transform);
	void Submit(Model& model, const Matrix4x4& world, RenderDimension dimension);
	void Submit(Sprite& sprite, const Transform2D& transform);
	void Submit(Sprite& sprite, const Matrix4x4& world, RenderDimension dimension);
	void Submit2D(Model& model, Transform& transform);
	void SubmitDebugWire(Model& model, const Transform& transform);
	void SubmitEmitter(ParticleEmitter& emitter, const Vector3* billboardOrigin = nullptr);
	bool MapGamePoint(const Vector2& clientPoint, Vector2& gamePoint) const;
	void SubmitLine(const Vector3& start, const Vector3& end, const Vector4& color);
	void SubmitBeam(const Beam& beam);
	void SubmitPostEffect(const PostEffect& effect);


private:
	bool isDebugWindow_ = false;

	//========基盤関係========

	PipelineStateManager psoManager_;
	std::unordered_map<std::string, Surface> surfaces_;
	void LoadSurfaces();
	PSOHandle debugWirePSO_;
	PSOHandle sprite2DPSO_;
	PSOHandle modelNoUV2DPSO_;
	PSOHandle particlePSO_;
	PSOHandle particleAlphaPSO_;
	PSOHandle particleNoUVPSO_;
	PSOHandle particleNoUVAlphaPSO_;
	PSOHandle beamPSO_;
	Scene3DPipeline scene3D_;
	Scene2DPipeline scene2D_;
	RenderTexture composedSceneTexture_;
	std::array<RenderTexture, 2> postEffectTextures_;
	struct PostEffectItem {
		PSOHandle pso;
		std::array<std::byte, Material::kShaderParameterBytes> parameters;
		bool isOpaqueOnly;
	};
	std::vector<PostEffectItem> postEffectQueue_;

	GraphicsDevice* graphicsDevice_ = nullptr;
	AssetsManager* assetsManager_ = nullptr;
	Clock* clock_ = nullptr;

private:


	void RenderOpaque(const std::vector<RenderItem>& queue, const Matrix4x4& cameraMatrix, FrameContext* currentFrame);
	void RenderTransparent(const std::vector<RenderItem>& queue, Camera* camera, const Matrix4x4& cameraMatrix, FrameContext* currentFrame);
	void Render2DItems(const std::vector<RenderItem>& queue, const Matrix4x4& cameraMatrix, FrameContext* currentFrame);
	RenderTexture& RenderPostEffects(FrameContext* currentFrame, RenderTexture& source, bool isOpaqueOnly);
	void Compose(FrameContext* currentFrame, RenderTexture& sceneTexture);
	void Present(FrameContext* currentFrame, D3D12_VIEWPORT* viewport, D3D12_RECT* scissorRect, D3D12_CPU_DESCRIPTOR_HANDLE* dsvHandle);

	//========Draw関係========
	void ExecuteDrawCall(const RenderItem& item, const Matrix4x4& cameraMatrix, ID3D12GraphicsCommandList* commandList, uint32_t frame);
	void Execute2DDrawCall(const RenderItem& item, PSOHandle scene2DPSO, const Matrix4x4& cameraMatrix, ID3D12GraphicsCommandList* commandList, uint32_t frame);
	void ExecuteParticleDrawCall(const RenderParticleItem& item, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame);
	void ExecuteBeamDrawCall(const Beam& beam, const Camera& camera, ID3D12GraphicsCommandList* commandList, uint32_t frame);
	bool Resolve3DSurface(RenderItem& item) const;
	void DrawMesh(const RenderItem& item, ID3D12GraphicsCommandList* commandList);
	void ExecuteLineDrawCall(const std::vector<RenderLineItem>& lines, Camera* camera, ID3D12GraphicsCommandList* commandList, uint32_t frame);

	std::vector<Camera*> activeCameras_;

	DirectionalLight* directionalLight_ = nullptr;



private:
	WindowSize resolution_;
	Vector2 gameViewOrigin_{};
	Vector2 gameViewSize_{};

	static const uint32_t kDrawsPerPage = 1024;
	std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> frameBufferResource_;
	std::vector<FrameBuffer*> frameBufferData_;

	//大きめに確保
	std::vector<ConstantBufferPool> wvpConstantBuffer_;

	std::vector<ConstantBufferPool> materialConstantBuffer_;
	std::vector<ConstantBufferPool> shaderParameterConstantBuffer_;

	static const uint32_t kInitialLineDrawCapacity = 1024;
	std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> lineVertexResource_;
	std::vector<LineVertex*> lineVertexData_;
	std::vector<size_t> lineVertexCapacity_;
	std::vector<std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>>> retiredLineVertexResources_;
	bool EnsureLineVertexCapacity(uint32_t frame, size_t vertexCount);


	static constexpr uint32_t kParticleCapacityPerFrame = 4096;
	std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> particleResource_;
	std::vector<ParticleForGPU*> particleMapped_;
	std::vector<D3D12_GPU_DESCRIPTOR_HANDLE> particleSrvGPU_;
	std::vector<uint32_t> particleUsed_;
};

template<class T>
Renderer::ConstantBufferPool::Allocation<T> Renderer::ConstantBufferPool::Allocate() {
	if (sizeof(T) > elementSize_ || pageCapacity_ == 0 || !graphicsDevice_) {
		Logger::Log("Invalid constant buffer pool allocation\n");
		return {};
	}

	const size_t pageIndex = currentIndex_ / pageCapacity_;
	const size_t indexInPage = currentIndex_ % pageCapacity_;
	if (pageIndex == pages_.size() && !AddPage()) {
		return {};
	}

	if (pageIndex >= pages_.size()) {
		Logger::Log("Constant buffer pool page index overflow\n");
		return {};
	}

	Allocation<T> result;

	result.cpu = reinterpret_cast<T*>(pages_[pageIndex].mapped + indexInPage * stride_);
	result.gpu = pages_[pageIndex].buffer->GetGPUVirtualAddress() + indexInPage * stride_;

	currentIndex_++;
	return result;
}

} // namespace NemoEngine
