#pragma once
#include "d3d12.h"
#include <wrl.h>

#include <NemoEngine/Math/Math.h>
#include <NemoEngine/Graphics/GraphicsComponent/GraphicsComponent.h>


namespace NemoEngine {

class Renderer;

class DirectionalLight {
	friend class Renderer;
public:
	Vector4 color_ = { 1.0f,1.0f,1.0f,1.0f };
	Vector3 direction_ = { 0.0f,-1.0f,0.0f };
	float intensity_ = 1.0f;

	DirectionalLightData GetDirectionalLightData() { return { color_,direction_,intensity_}; };
};



} // namespace NemoEngine