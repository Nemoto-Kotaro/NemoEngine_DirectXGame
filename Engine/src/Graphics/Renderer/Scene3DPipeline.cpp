#include "Graphics/Renderer/Scene3DPipeline.h"

#include <cassert>
#include <algorithm>
#include "Graphics/Frame/FrameContext.h"
#include "Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Graphics/Renderer/Renderer.h"
#include <NemoEngine/Graphics/Camera/Camera.h>

namespace NemoEngine {

void Scene3DPipeline::Initialize(GraphicsDevice* graphicsDevice, WindowSize resolution) {
	target_.Create(graphicsDevice->GetDevice(), resolution, graphicsDevice);
}

void Scene3DPipeline::Finalize() {
	beamQueue_.clear();
	target_.Release();
	opaqueQueue_.clear();
	transparentQueue_.clear();
	lineQueue_.clear();
}

void Scene3DPipeline::BeginFrame() {
	beamQueue_.clear();
	opaqueQueue_.clear();
	transparentQueue_.clear();
	lineQueue_.clear();
	particleQueue_.clear();
}

void Scene3DPipeline::Submit(const RenderItem& item, bool transparent) {
	(transparent ? transparentQueue_ : opaqueQueue_).push_back(item);
}

void Scene3DPipeline::SubmitLine(const RenderLineItem& item) {
	lineQueue_.push_back(item);
}

void Scene3DPipeline::SubmitEmitter(const RenderParticleItem& item) {
	particleQueue_.push_back(item);
}

void Scene3DPipeline::SubmitBeam(const Beam& beam) {
	beamQueue_.push_back(beam);
}

RenderTexture& Scene3DPipeline::Render(FrameContext* frame, const std::vector<Camera*>& cameras, Renderer& renderer) {
	if (target_.GetRTVCPU()->ptr == 0 || target_.GetDSVCPU()->ptr == 0 || target_.GetSRVGPU()->ptr == 0) {
		return target_;
	}

	assert(frame != nullptr);
	auto* commandList = frame->commandList.Get();
	target_.TransitionToBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET, commandList);
	commandList->RSSetViewports(1, target_.GetViewport());
	commandList->RSSetScissorRects(1, target_.GetScissorRect());
	commandList->OMSetRenderTargets(1, target_.GetRTVCPU(), false, target_.GetDSVCPU());
	const float clearColor[] = { 0.1f, 0.25f, 0.5f, 1.0f };
	commandList->ClearRenderTargetView(*target_.GetRTVCPU(), clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(*target_.GetDSVCPU(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	RenderTexture* output = &target_;
	for (Camera* camera : cameras) {
		const Matrix4x4& viewProjection = camera->GetViewProjection3DMatrix();
		renderer.RenderOpaque(opaqueQueue_, viewProjection, frame);
		if (cameras.size() == 1 && std::any_of(renderer.postEffectQueue_.begin(), renderer.postEffectQueue_.end(), [](const auto& effect) { return effect.isOpaqueOnly; })) {
			target_.TransitionToBarrier(D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, commandList);
			output = &renderer.RenderPostEffects(frame, target_, true);
			output->TransitionToBarrier(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET, commandList);
			commandList->RSSetViewports(1, output->GetViewport());
			commandList->RSSetScissorRects(1, output->GetScissorRect());
			// 色の出力先だけを切り替え、透明物の遮蔽には元の3D深度を使う。
			commandList->OMSetRenderTargets(1, output->GetRTVCPU(), false, target_.GetDSVCPU());
		}

		renderer.RenderTransparent(transparentQueue_, camera, viewProjection, frame);
		for (const Beam& beam : beamQueue_) {
			renderer.ExecuteBeamDrawCall(beam, *camera, commandList, frame->index);
		}

		for (const RenderParticleItem& item : particleQueue_) {
			if (item.blendMode != BlendMode::kNormal) {
				renderer.ExecuteParticleDrawCall(item, *camera, commandList, frame->index);
			}
		}

		std::vector<std::pair<float, const RenderParticleItem*>> alphaParticles;
		for (const auto& item : particleQueue_) {
			if (item.blendMode != BlendMode::kNormal || item.instances.empty()) {
				continue;
			}

			Vector3 center{};
			for (const auto& instance : item.instances) {
				center += instance.transform.translate;
			}

			center = center / static_cast<float>(item.instances.size());
			const auto& view = camera->GetViewMatrix();
			if (item.billboardOrigin) {
				const Vector3& origin = *item.billboardOrigin;
				center = origin + QuaternionMath::RotateVector(camera->GetTransform().rotation, center - origin);
			}

			const float depth = center.x * view.m[0][2] + center.y * view.m[1][2] + center.z * view.m[2][2];
			alphaParticles.emplace_back(depth, &item);
		}

		std::stable_sort(alphaParticles.begin(), alphaParticles.end(),
			[](const auto& a, const auto& b) { return a.first > b.first; });
		// shortcut: パーティクル同士の順序を整える。透明モデルとの交差が必要になったら同じキューに統合する。
		for (const auto& entry : alphaParticles) {
			renderer.ExecuteParticleDrawCall(*entry.second, *camera, commandList, frame->index);
		}

		renderer.ExecuteLineDrawCall(lineQueue_, camera, commandList, frame->index);
	}

	output->TransitionToBarrier(D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, commandList);
	return *output;
}

} // namespace NemoEngine
