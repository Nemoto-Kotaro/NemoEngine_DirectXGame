#pragma once

#include <vector>

#include "Graphics/RenderTexture/RenderTexture.h"
#include "Graphics/Renderer/RenderItem.h"

namespace NemoEngine {

class Camera;
struct FrameContext;
class GraphicsDevice;
class Renderer;

// 2D scene is an independent transparent layer; submission order is draw order.
class Scene2DPipeline {
public:
	void Initialize(GraphicsDevice* graphicsDevice, WindowSize resolution);
	void Finalize();
	void BeginFrame();
	void Submit(const RenderItem& item);
	void Render(FrameContext* frame, Camera* camera, Renderer& renderer);
	RenderTexture& GetTarget() { return target_; }

private:
	RenderTexture target_;
	std::vector<RenderItem> queue_;
};

} // namespace NemoEngine
