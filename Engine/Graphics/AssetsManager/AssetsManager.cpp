#include "AssetsManager.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Engine/Graphics/DirectXCommon/DirectXCommon.h"



void AssetsManager::Initialize(GraphicsDevice* graphicsDevice, DirectXCommon* directXCommon) {
	textureManager_.Initialize(graphicsDevice, directXCommon);
	meshManager_.Initialize(graphicsDevice);
}
