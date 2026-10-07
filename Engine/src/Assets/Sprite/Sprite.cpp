#include <NemoEngine/Assets/Sprite/Sprite.h>
#include "Core/EngineCore/EngineCore.h"

namespace NemoEngine {

Sprite::Sprite() {
	material_.enableLighting = false;
	texture_ = EngineCore::GetWhite1x1Texture();
}


} // namespace NemoEngine
