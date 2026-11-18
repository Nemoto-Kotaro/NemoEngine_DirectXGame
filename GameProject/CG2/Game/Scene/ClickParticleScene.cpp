#include "ClickParticleScene.h"
#include <NemoEngine/NemoEngine.h>
#include <vector>

#ifdef USE_IMGUI
#include <imgui.h>
#include <imgui_stdlib.h>
#endif

using namespace NemoEngine;

void ClickParticleScene::Initialize() {
}

void ClickParticleScene::Update() {
#ifdef USE_IMGUI
	if (!ImGui::GetIO().WantTextInput && IsKeyTrigger(DIK_SPACE)) {
#else
	if (IsKeyTrigger(DIK_SPACE)) {
#endif
		ChangeScene("Game");
		return;
	}

	const float deltaTime = GetDeltaTime();
	for (ParticleEffect& effect : effects_) {
		effect.Update(deltaTime);
	}

	std::erase_if(effects_, [](const ParticleEffect& effect) {
		return effect.IsFinished();
	});

#ifdef USE_IMGUI
	if (ImGui::Begin("Click Particle")) {
		ImGui::Text("Space To Change Scene");
		ImGui::Separator();
		ImGui::Text("クリックで作成したパーティクルを発生させるデモです");
		ImGui::Separator();
		ImGui::TextUnformatted("ゲーム画面を左クリックして再生");
		ImGui::InputText("Preset Path", &presetPath_);
		ImGui::DragFloat("カメラからの奥行き", &particleDepth_, 0.1f, 0.1f, 50.0f,
			"%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::TextDisabled("Loopパーティクルはクリックごとに1秒間");
	}

	ImGui::End();
#endif
}

void ClickParticleScene::PostUpdate() {
	if (!IsMouseTrigger(MouseLeft)) {
		return;
	}

	Vector2 point;
	if (!GetGameMousePoint(point)) {
		return;
	}

	const Vector2 resolution = GetResolution();
	const float screenX = 2.0f * point.x / resolution.x - 1.0f;
	const float screenY = 1.0f - 2.0f * point.y / resolution.y;
	const Camera& camera = *GetActiveCamera();
	const Matrix4x4& projection = camera.GetProjection3DMatrix();
	const Vector3 viewPosition{ screenX * particleDepth_ / projection.m[0][0],
		screenY * particleDepth_ / projection.m[1][1], particleDepth_ };
	const Vector3 worldPosition = TransformCoord(viewPosition, MatrixMath::Inverse(camera.GetViewMatrix()));

	ParticleEffectPreset preset;
	if (!preset.Load(presetPath_)) {
		Logger::Log("Failed to load particle preset: " + presetPath_ + "\n");
		return;
	}

	for (ParticleEmitterPreset& emitter : preset.emitters) {
		if (emitter.isRepeating && emitter.duration < 0.0f) {
			emitter.duration = 1.0f;
		}
	}

	ParticleEffect effect;
	if (!effect.Play(preset, worldPosition)) {
		Logger::Log("Failed to play particle preset: " + presetPath_ + "\n");
		return;
	}

	effects_.push_back(std::move(effect));
}

void ClickParticleScene::Draw() {
	for (ParticleEffect& effect : effects_) {
		effect.Draw();
	}
}
