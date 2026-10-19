#include "GameScene.h"
#include <NemoEngine/NemoEngine.h>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

void GameScene::Initialize() {
	sprite_.LoadTexture("resources/Textures/star.png");
	sprite_.GetTransform().scale = { 160.0f, 160.0f };
	const Vector2 resolution = GetResolution();
	sprite_.GetTransform().position = { resolution.x * 0.75f, resolution.y * 0.5f };

	Model quad = CreatePrimitiveModel(PrimitiveType::Quad);
	particleEmitter_.SetModel(quad);
	particleEmitter_.SetTextureForAllSubMeshes(TextureLoad("resources/Textures/star.png"));
	auto& spawn = particleEmitter_.GetSpawnSettings();
	spawn.localOffset = Vector3Parameter::Range({ -1.0f, -1.0f, -1.0f }, { 1.0f, 1.0f, 1.0f });
	spawn.velocity = Vector3Parameter::Range({ -0.5f, 0.5f, -0.5f }, { 0.5f, 1.5f, 0.5f });
	spawn.lifetime = FloatParameter::Range(2.0f, 4.0f);
	spawn.endScale = Vector3Parameter::Fixed({});
	spawn.endColor = Vector4Parameter::Fixed({ 1.0f, 1.0f, 1.0f, 0.0f });
	particleEmitter_.Emit(32);
}

void GameScene::Update() {
	const float deltaTime = GetDeltaTime();
	particleEmitter_.Update(deltaTime);
	emitTimer_ += deltaTime;
	if (emitTimer_ >= 0.25f) {
		particleEmitter_.Emit(8);
		emitTimer_ = 0.0f;
	}

#ifdef USE_IMGUI
	ImGui::Begin("Particles");
	ImGui::Text("Alive: %zu", particleEmitter_.GetParticles().size());
	const bool modelChanged = ImGui::Combo("Model", &modelChoice_, "Quad\0Weapon\0");
	const bool textureChanged = ImGui::Combo("Texture", &textureChoice_, "White\0Star\0");
	if (modelChanged || textureChanged) {
		Model selectedModel;
		if (modelChoice_ == 0) {
			selectedModel = CreatePrimitiveModel(PrimitiveType::Quad);
		} else {
			selectedModel = ModelLoad("resources/Models/Weapon/PlayerWeapon.obj");
		}
		particleEmitter_.SetModel(selectedModel);
		if (textureChoice_ == 0) {
			particleEmitter_.SetTextureForAllSubMeshes(GetWhiteTexture1x1());
		} else {
			particleEmitter_.SetTextureForAllSubMeshes(TextureLoad("resources/Textures/star.png"));
		}
	}
	ImGui::DragFloat3("Emitter position", &particleEmitter_.GetTransform().translate.x, 0.05f);
	float spawnHalfSize = particleEmitter_.GetSpawnSettings().localOffset.x.max;
	if (ImGui::DragFloat("Spawn half-size", &spawnHalfSize, 0.05f, 0.0f, 10.0f)) {
		particleEmitter_.GetSpawnSettings().localOffset = Vector3Parameter::Range(
			{ -spawnHalfSize, -spawnHalfSize, -spawnHalfSize },
			{ spawnHalfSize, spawnHalfSize, spawnHalfSize });
	}
	if (ImGui::Button("Emit 32")) {
		particleEmitter_.Emit(32);
	}
	ImGui::End();
#endif
}

void GameScene::Draw() {
	sprite_.Draw();
	particleEmitter_.DrawDebug();
	DrawParticleEmitter(particleEmitter_);
}
