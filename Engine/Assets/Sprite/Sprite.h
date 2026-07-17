#pragma once
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"
#include "Engine/Assets/AssetsHandle/AssetsHandle.h"
#include "Engine/Math/Math.h"


namespace NemoEngine {

class Sprite {
public:
	Sprite();
	Material material_ = { {1.0f,1.0f,1.0f,1.0f},false, {{1.0f,1.0f},0.0f,{0.0f,0.0f}},PSOType::Opaque };
	Texture texture_;
	uint32_t layerMask_ = RenderLayer::Layer_UI;
};




} // namespace NemoEngine