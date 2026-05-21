#pragma once

#include "Engine/Assets/Sprite/Sprite.h"
#include "GraphicsDevice.h"

class SpriteManager {
public:
	void Initialize(GraphicsDevice* graphicsDevice);
	Sprite Load();

private:
	GraphicsDevice* graphicsDevice_;
};

