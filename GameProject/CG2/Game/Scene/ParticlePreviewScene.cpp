#include "ParticlePreviewScene.h"
#include <NemoEngine/NemoEngine.h>


#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

void ParticlePreviewScene::Initialize() {
	Camera* camera = GetActiveCamera();
	Transform cameraTransform = camera->GetTransform();
	cameraTransform.translate.z = -16.0f;
	camera->SetTransform(cameraTransform);

	for (Preview& preview : previews_) {
		preview.isLoaded = preview.preset.Load(preview.path);
	}

	Replay(true);
}

void ParticlePreviewScene::Replay(bool includeContinuous) {
	replayTimer_ = 0.0f;
	for (Preview& preview : previews_) {
		if (preview.isLoaded && (includeContinuous || !preview.isContinuous)) {
			preview.isLoaded = preview.effect.Play(preview.preset, preview.position);
		}
	}
}

void ParticlePreviewScene::Update() {
#ifdef USE_IMGUI
	if (!ImGui::GetIO().WantTextInput && IsKeyTrigger(DIK_SPACE)) {
#else
	if (IsKeyTrigger(DIK_SPACE)) {
#endif
		ChangeScene("ClickParticle");
		return;
	}

	const float deltaTime = GetDeltaTime();
	replayTimer_ += deltaTime;
	for (Preview& preview : previews_) {
		if (preview.isLoaded) {
			preview.effect.Update(deltaTime);
		}
	}

	if (replayTimer_ >= 3.0f) {
		Replay(false);
	}

#ifdef USE_IMGUI
	if (ImGui::Begin("Particle Gallery")) {
		ImGui::Text("Space To Change Scene");
		ImGui::Separator();
		ImGui::Text("いくつかのパーティクルを配置したシーンです");
		ImGui::Separator();

		ImGui::Checkbox("Bloom", &isBloomEnabled_);
		if (ImGui::Button("Replay")) {
			Replay(true);
		}

		ImGui::Separator();
		for (const Preview& preview : previews_) {
			ImGui::Text("%s%s", preview.name, preview.isContinuous ? " (Continuous)" : "");
			if (!preview.isLoaded) {
				ImGui::Text("Load failed: %s", preview.path);
			}
		}
	}

	ImGui::End();
#endif
}

void ParticlePreviewScene::Draw() {
	for (Preview& preview : previews_) {
		preview.effect.Draw();
	}

	if (isBloomEnabled_) {
		ApplyPostEffect("Bloom", BloomParameters{});
	}
}
