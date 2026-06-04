#pragma once
#include "d3d12.h"
#include <wrl.h>

#include "Engine/Assets/AssetsHandle/AssetsHandle.h"
#include "Engine/Math/Math.h"
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"



class Model {
	friend class Renderer;
public:

	Transform transform_ = { { 1.0f,1.0f,1.0f },QuaternionMath::Identity(), { 0.0f,0.0f,0.0f } };
	Vector3 rotationEdit_ = QuaternionMath::ToEuler(transform_.rotation);

	RenderLayer layerMask_ = RenderLayer::Layer_Object;

	Material material_ = { {1.0f,1.0f,1.0f,1.0f},true, {{1.0f,1.0f},0.0f,{0.0f,0.0f}},PSOType::Opaque };
	Texture texture_;
	MeshHandle meshHandle_;
};

