#include "GameScene.h"
#include <NemoEngine/NemoEngine.h>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

void GameScene::Initialize() {
	Model quad = CreatePrimitiveModel(PrimitiveType::Quad);
	particleEmitter_.SetModel(quad);
	particleEmitter_.SetTextureForAllSubMeshes(TextureLoad("Resources/Textures/UVChecker.png"));
	particleEmitter_.blendMode = BlendMode::kNormal;
	particleEmitter_.Emit(kParticleCount);

	auto& particles = particleEmitter_.GetParticles();
	for (size_t i = 0; i < particles.size(); ++i) {
		const float offset = static_cast<float>(i) - static_cast<float>(kParticleCount - 1) * 0.5f;
		particles[i].GetTransform().translate = {
			offset * spacing_.x,
			offset * spacing_.y,
			0.0f
		};
	}
}

void GameScene::Update() {
#ifdef USE_IMGUI
	if (!ImGui::GetIO().WantTextInput && IsKeyTrigger(DIK_SPACE)) {
#else
	if (IsKeyTrigger(DIK_SPACE)) {
#endif
		ChangeScene("ParticlePreview");
		return;
	}

#ifdef USE_IMGUI

	if (ImGui::Begin("ParticleInstancing")) {
		ImGui::Text("Space To Change Scene");
		ImGui::Separator();
		ImGui::Text("課題の最低要件のシーンです");
	}

	ImGui::End();
#endif
}

void GameScene::Draw() {
	DrawParticleEmitter(particleEmitter_);
}
