#include "Model.h"
#include "Engine/EngineCore.h"

namespace NemoEngine {

Model::Model() {
	texture_ = EngineCore::GetWhite1x1Texture();
}

} // namespace NemoEngine