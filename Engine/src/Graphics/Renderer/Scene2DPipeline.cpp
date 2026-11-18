#include "Graphics/Renderer/Scene2DPipeline.h"

#include <cassert>
#include "Graphics/Frame/FrameContext.h"
#include "Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Graphics/Renderer/Renderer.h"
#include <NemoEngine/Graphics/Camera/Camera.h>

namespace NemoEngine {

void Scene2DPipeline::Initialize(GraphicsDevice* graphicsDevice, WindowSize resolution) {
	target_.Create(graphicsDevice->GetDevice(), resolution, graphicsDevice, false, true);
}

void Scene2DPipeline::Finalize() {
	target_.Release();
	queue_.clear();
}

void Scene2DPipeline::BeginFrame() {
	queue_.clear();
}

void Scene2DPipeline::Submit(const RenderItem& item) {
	queue_.push_back(item);
}

void Scene2DPipeline::Render(FrameContext* frame, Camera* camera, Renderer& renderer) {
	if (target_.GetRTVCPU()->ptr == 0 || target_.GetSRVGPU()->ptr == 0) {
		return;
	}

	assert(frame != nullptr);
	auto* commandList = frame->commandList.Get();
	target_.TransitionToBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET, commandList);
	commandList->RSSetViewports(1, target_.GetViewport());
	commandList->RSSetScissorRects(1, target_.GetScissorRect());
	commandList->OMSetRenderTargets(1, target_.GetRTVCPU(), false, nullptr);
	const float transparent[] = { 0.0f, 0.0f, 0.0f, 0.0f };
	commandList->ClearRenderTargetView(*target_.GetRTVCPU(), transparent, 0, nullptr);
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	if (camera != nullptr) {
		renderer.Render2DItems(queue_, camera->GetViewProjection2DMatrix(), frame);
	}

	target_.TransitionToBarrier(D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, commandList);
}

} // namespace NemoEngine
