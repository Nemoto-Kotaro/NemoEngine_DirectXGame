#pragma once
#include "d3d12.h"
#include <wrl.h>

#include "Engine/Assets/AssetsHandle/AssetsHandle.h"
#include "Engine/Math/Math.h"
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"



namespace NemoEngine {

class Model {
	friend class Renderer;
public:
	Model();
	RenderLayer layerMask_ = RenderLayer::Layer_Object;

	Material material_ = { {1.0f,1.0f,1.0f,1.0f},true, {{1.0f,1.0f},0.0f,{0.0f,0.0f}},PSOType::Opaque };
	Texture texture_;
	MeshHandle meshHandle_;
};



} // namespace NemoEngine