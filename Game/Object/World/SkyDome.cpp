#include "SkyDome.h"
#include "Game/Bootstrap/InitializeGame.h"
#include <algorithm>

using namespace NemoEngine;

void SkyDome::Initialize(const std::string& texturePath, bool useTransparency, bool enableLighting) {
	model_ = ModelLoad("resources/Models/SkySphere/ALSkySphere.obj");
	for (std::size_t i = 0; i < model_.GetSubMeshCount(); ++i) {
		Material& material = model_.GetMaterial(i);
		material.enableLighting = enableLighting;
		const float brightness = enableLighting ? 1.0f : 1.15f;
		material.color.x = brightness;
		material.color.y = brightness;
		material.color.z = brightness;
		if (!texturePath.empty()) {
			model_.SetTexture(i, TextureLoad(texturePath));
		}

		if (useTransparency) {
			material.alphaMode = AlphaMode::kBlend;
		}

	}

}


void SkyDome::Draw() {
	DrawModel(model_,transform_);
}

void SkyDome::SetScale(float scale) {
	transform_.scale = { scale, scale, scale };
}

void SkyDome::SetOpacity(float opacity) {
	const float alpha = std::clamp(opacity, 0.0f, 1.0f);
	for (std::size_t i = 0; i < model_.GetSubMeshCount(); ++i) {
		model_.GetMaterial(i).color.w = alpha;
	}

}
