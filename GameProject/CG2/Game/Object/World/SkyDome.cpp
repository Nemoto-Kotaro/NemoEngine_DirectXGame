#include "SkyDome.h"
#include "Game/Initialize/InitializeGame.h"
#include <algorithm>

using namespace NemoEngine;

void SkyDome::Initialize(const std::string& texturePath, bool useTransparency, bool enableLighting) {
	object_.LoadModel("Resources/Models/SkySphere/ALSkySphere.obj");
	Model& model = object_.GetModel();
	for (std::size_t i = 0; i < model.GetSubMeshCount(); ++i) {
		Material& material = model.GetMaterial(i);
		material.enableLighting = enableLighting;
		const float brightness = enableLighting ? 1.0f : 1.15f;
		material.color.x = brightness;
		material.color.y = brightness;
		material.color.z = brightness;
		if (!texturePath.empty()) {
			model.SetTexture(i, TextureLoad(texturePath));
		}

		if (useTransparency) {
			material.alphaMode = AlphaMode::kBlend;
		}

	}

}


void SkyDome::Draw() {
	if (object_.HasVisual()) {
		DrawModel(object_.GetModel(), object_.GetWorldMatrix(), RenderDimension::Render3D);
	}
}

void SkyDome::SetScale(float scale) {
	object_.GetTransform().scale = { scale, scale, scale };
}

void SkyDome::SetOpacity(float opacity) {
	const float alpha = std::clamp(opacity, 0.0f, 1.0f);
	Model& model = object_.GetModel();
	for (std::size_t i = 0; i < model.GetSubMeshCount(); ++i) {
		model.GetMaterial(i).color.w = alpha;
	}

}
