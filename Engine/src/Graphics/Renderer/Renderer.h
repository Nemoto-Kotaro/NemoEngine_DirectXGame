#pragma once
#include <d3d12.h>
#include <vector>

#include "Graphics/RenderTexture/RenderTexture.h"
#include "Graphics/PipelineState/PipelineState.h"
#include "Graphics/Frame/FrameContext.h"
#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <NemoEngine/Core/Logger/Logger.h>
#include <NemoEngine/Core/EngineSetting/EngineSetting.h>
#include <NemoEngine/Graphics/Render/RenderType.h>
#include "Graphics/Renderer/ShaderData.h"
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



class Renderer {
public:

private:
	struct RenderItem {
		MeshResource* meshResource;
		Material material;
		Texture texture;
		Matrix4x4 world;
	};

	struct RenderLineItem {
		Vector3 start;
		Vector3 end;
		Vector4 color;
	};

	//レンダーキュー
	std::vector<RenderItem> renderOpaqueQueue_;
	std::vector<RenderItem> renderTransparentQueue_;
	std::vector<RenderItem> renderOpaque2DQueue_;
	std::vector<RenderItem> renderTransparent2DQueue_;
	std::vector<RenderLineItem> renderLineQueue_;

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
		Microsoft::WRL::ComPtr<ID3D12Resource> buffer_;
		uint8_t* mapped_ = nullptr;
		uint32_t elementSize_ = 0;
		uint32_t maxCount_ = 0;
		uint32_t stride_ = 0;   // 256アライン済みサイズ
		uint32_t currentIndex_ = 0;
	};

public:

	void Initialize(GraphicsDevice* graphicsDevice, ShaderCompiler* shaderCompiler, AssetsManager* assetsManager, Clock* clock, WindowSize resolution, WindowSize clientSize, uint32_t frameCount);
	void Finalize();

	void BeginFrame(ID3D12GraphicsCommandList* commandList);
	void Render(FrameContext* cureentFrame, D3D12_VIEWPORT* viewport, D3D12_RECT* scissorRect, D3D12_CPU_DESCRIPTOR_HANDLE* dsvHandle);


	void Flush(FrameContext* cureentFrame, Camera* camera);

	void SetCamera(Camera* camera);

	void SetLight(DirectionalLight& light);
	void Submit(Model& model, const Transform& transform);
	void Submit(Model& model, const Matrix4x4& world, RenderDimension dimension);
	void Submit(Sprite& sprite, const Transform2D& transform);
	void Submit(Sprite& sprite, const Matrix4x4& world, RenderDimension dimension);
	void Submit2D(Model& model, Transform& transform);
	void SubmitLine(const Vector3& start, const Vector3& end, const Vector4& color);


private:
	bool isDebugWindow_ = false;

	//========基盤関係========

	PipelineStateManager psoManager_;
	RenderTexture mainSceneTexture_;

	GraphicsDevice* graphicsDevice_ = nullptr;
	AssetsManager* assetsManager_ = nullptr;
	Clock* clock_ = nullptr;

private:


	void RenderOpaque(const std::vector<RenderItem>& queue, const Matrix4x4& cameraMatrix, FrameContext* currentFrame);
	void RenderTransparent(const std::vector<RenderItem>& queue, Camera* camera, const Matrix4x4& cameraMatrix, FrameContext* currentFrame);
	void RenderTransparent2D(const std::vector<RenderItem>& queue, const Matrix4x4& cameraMatrix, FrameContext* currentFrame);

	//========Draw関係========
	void ExecuteDrawCall(const RenderItem& sprite, const Matrix4x4& cameraMatrix, ID3D12GraphicsCommandList* commandList, uint32_t frame);
	void ExecuteLineDrawCall(Camera* camera, ID3D12GraphicsCommandList* commandList, uint32_t frame);

	std::vector<Camera*> activeCameras_;

	DirectionalLight* directionalLight_;



private:
	WindowSize windowSize_;

	//全画面時に書きこむ画像
	D3D12_VERTEX_BUFFER_VIEW screenVertexBufferView_;
	D3D12_INDEX_BUFFER_VIEW screenIndexBufferView_;
	Microsoft::WRL::ComPtr<ID3D12Resource> screenVertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> screenIndexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> screenMaterialResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> screenWVPResource_;
	VertexData* screenVertexData_ = nullptr;
	MaterialData* screenMaterialData_ = nullptr;
	uint32_t* screenIndexData_ = nullptr;
	TransformationMatrix* screenWVPData_ = nullptr;

	void ScreenResource(GraphicsDevice* graphicsDevice);


	static const uint32_t kMaxDrawCount = 1024; // 1フレームに描画できる最大数
	std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> frameBufferResource_;
	std::vector<FrameBuffer*> frameBufferData_;

	//大きめに確保
	std::vector<ConstantBufferPool> wvpConstantBuffer_;

	std::vector<ConstantBufferPool> materialConstantBuffer_;


	static const uint32_t kMaxLineDrawCount = 1024;//位置フレームに描画できるlineの数
	std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> lineVertexResource_;
	std::vector<LineVertex*> lineVertexData_;
};

template<class T>
Renderer::ConstantBufferPool::Allocation<T> Renderer::ConstantBufferPool::Allocate() {
	assert(currentIndex_ < maxCount_);

	Allocation<T> result;

	result.cpu = reinterpret_cast<T*>(mapped_ + currentIndex_ * stride_);
	result.gpu = buffer_->GetGPUVirtualAddress() + currentIndex_ * stride_;

	currentIndex_++;
	return result;
}

} // namespace NemoEngine
