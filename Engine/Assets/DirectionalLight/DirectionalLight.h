#pragma once
#include "d3d12.h"
#include <wrl.h>

#include "Engine/Math/Math.h"

class Renderer;
struct DirectionalLightData {
	Vector4 color;
	Vector3 direction;
	float intensity;
};

class DirectionalLight {
	friend class Renderer;
public:
	DirectionalLight();

	Vector4 color_ = { 1.0f,1.0f,1.0f,1.0f };
	Vector3 direction_ = { 0.0f,-1.0f,0.0f };
	float intensity_ = 1.0f;

private:
	void UpdateGPUData();
	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
	DirectionalLightData* directionalLightData_ = nullptr;
};

