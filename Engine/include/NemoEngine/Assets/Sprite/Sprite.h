#pragma once
#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <NemoEngine/Math/Math.h>


namespace NemoEngine {

class Sprite {
public:
	Sprite();
	Material material_ = { {1.0f,1.0f,1.0f,1.0f},false, {{1.0f,1.0f},0.0f,{0.0f,0.0f}},"Opaque" };
	Texture texture_;
};




} // namespace NemoEngine
