#pragma once

#include "Engine/Graphics/AssetsManager/TextureManager/TextureManager.h"
#include "Engine/Graphics/AssetsManager/MeshManager/MeshManager.h"
#include "Engine/Graphics/AssetsManager/MaterialManager/MaterialManager.h"

class DirectXCommon;
class GraphicsDevice;

class AssetsManager {
private:
	TextureManager textureManager_;
	MeshManager meshManager_;

public:
	TextureManager* GetTextureManager() { return &textureManager_; };
	MeshManager* GetMeshManager() { return &meshManager_; };

	void Initialize(GraphicsDevice* graphicsDevice, DirectXCommon* directXCommon);


	Texture Load(const std::string& filePath);
};

