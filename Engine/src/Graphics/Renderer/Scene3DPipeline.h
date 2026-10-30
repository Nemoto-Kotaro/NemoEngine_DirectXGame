#pragma once

#include <vector>

#include "Graphics/RenderTexture/RenderTexture.h"
#include "Graphics/Renderer/RenderItem.h"
#include <NemoEngine/Graphics/Effects/Beam.h>

namespace NemoEngine {

class Camera;
struct FrameContext;
class GraphicsDevice;
class Renderer;

// 3D scene owns its render target and the draw requests that belong to it.
class Scene3DPipeline {
public:
	void Initialize(GraphicsDevice* graphicsDevice, WindowSize resolution);
	void Finalize();
	void BeginFrame();
	void Submit(const RenderItem& item, bool transparent);
	void SubmitLine(const RenderLineItem& item);
	void SubmitEmitter(const RenderParticleItem& item);
	void SubmitBeam(const Beam& beam);
	RenderTexture& Render(FrameContext* frame, const std::vector<Camera*>& cameras, Renderer& renderer);
	RenderTexture& GetTarget() { return target_; }

private:
	RenderTexture target_;
	std::vector<RenderItem> opaqueQueue_;
	std::vector<RenderItem> transparentQueue_;
	std::vector<RenderLineItem> lineQueue_;
	std::vector<RenderParticleItem> particleQueue_;
	std::vector<Beam> beamQueue_;
};

} // namespace NemoEngine
