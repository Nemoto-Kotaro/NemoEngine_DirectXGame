#include "BaseCharacter.h"



void BaseCharacter::Draw() {
	for (const auto& model : models_) {
		const std::string& name = model.first;
		NemoEngine::DrawModel(*model.second,modelTransforms_[name]);
	}
}