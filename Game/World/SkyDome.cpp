#include "SkyDome.h"
#include "Game/Initialize/InitializeGame.h"
#include <algorithm>

using namespace NemoEngine;

void SkyDome::Initialize(const std::string& texturePath, bool useTransparency, bool enableLighting) {
	model_ = LoadGameModel("resources/Models/SkySphere/ALSkySphere.obj");
	for (SubMesh& subMesh : model_.subMeshes_) {
		subMesh.material.enableLighting = enableLighting;
		const float brightness = enableLighting ? 1.0f : 1.15f;
		subMesh.material.color.x = brightness;
		subMesh.material.color.y = brightness;
		subMesh.material.color.z = brightness;
		if (!texturePath.empty()) {
			subMesh.texture = TextureLoad(texturePath);
		}

		if (useTransparency) {
			subMesh.material.psoName = "Transparent";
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
	for (SubMesh& subMesh : model_.subMeshes_) {
		subMesh.material.color.w = alpha;
	}

}
