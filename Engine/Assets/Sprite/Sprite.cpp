#include "Sprite.h"
#include "Engine/EngineCore.h"
#include "Engine/Debug/DebugUtility/DebugUtility.h"

Sprite::Sprite() {
	texture_ = EngineCore::GetWhite1x1Texture();
}
