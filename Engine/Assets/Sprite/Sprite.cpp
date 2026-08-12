#include "Sprite.h"
#include "Engine/EngineCore.h"
#include "Engine/Debug/DebugUtility/DebugUtility.h"

namespace NemoEngine {

Sprite::Sprite() {
	texture_ = EngineCore::GetWhite1x1Texture();
}


} // namespace NemoEngine