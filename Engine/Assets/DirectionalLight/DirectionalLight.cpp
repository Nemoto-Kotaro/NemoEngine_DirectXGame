#include "DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/Graphics/Renderer/Renderer.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"

DirectionalLight::DirectionalLight() {
	//---------光源のリソースを作る---------
	GraphicsDevice* device = OriginalEngine::GetGraphicsDevice();
	directionalLightResource_ = device->CreateBufferResource(sizeof(DirectionalLightData));
	directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));

	directionalLightData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData_->direction = { 0.0f,-1.0f,0.0f };
	directionalLightData_->intensity = 1.0f;
}


void DirectionalLight::UpdateGPUData() {
	directionalLightData_->color = color_;
	directionalLightData_->direction = Vector3Math::Normalize(direction_);
	directionalLightData_->intensity = intensity_;
}