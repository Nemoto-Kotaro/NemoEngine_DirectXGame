#include "BaseCharacter.h"

using namespace NemoEngine;



void BaseCharacter::Draw() {
	for (const auto& model : models_) {
		const std::string& name = model.first;
		DrawModel(*model.second,modelTransforms_[name]);
	}

}
