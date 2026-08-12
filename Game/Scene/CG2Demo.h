#pragma once
#include "Engine/NemoEngine.h"
#include <array>
#include <cstdint>
#include <vector>
#include <string>

enum class ModelKind {
	Sphere,
	Plane,
	Teapot,
	Bunny,
	MultiMesh,
	Suzanne,
	Sprite,
	Count
};

struct SpawnedModel {
	uint64_t id;
	ModelKind kind; 
	std::string name;
	NemoEngine::Model model;
	NemoEngine::Sprite sprite;
	NemoEngine::Transform transform;
	// Spriteのときだけ使う2D座標系のTransform。
	NemoEngine::Transform2D spriteTransform;
	NemoEngine::Vector3 rotateEdit;
	bool isAlive;
};



class CG2Demo : public NemoEngine::BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;
private:

	NemoEngine::Texture uvChecker_;
	NemoEngine::Sprite spriteTemplate_;
	NemoEngine::Sound padAButtonSound_;
	NemoEngine::Sound padBButtonSound_;
	NemoEngine::Sound padXButtonSound_;
	NemoEngine::Sound padYButtonSound_;
	NemoEngine::Sound padLeftShoulderSound_;
	NemoEngine::Sound padRightShoulderSound_;
	NemoEngine::Sound padLeftTriggerSound_;
	NemoEngine::Sound padRightTriggerSound_;
	float padAButtonVolume_ = 1.0f;
	float padBButtonVolume_ = 1.0f;
	float padXButtonVolume_ = 1.0f;
	float padYButtonVolume_ = 1.0f;
	float padLeftShoulderVolume_ = 1.0f;
	float padRightShoulderVolume_ = 1.0f;
	float padLeftTriggerVolume_ = 1.0f;
	float padRightTriggerVolume_ = 1.0f;
	std::array<NemoEngine::Model, static_cast<size_t>(ModelKind::Count)> modelTemplates_;

	std::vector<SpawnedModel> models_;
	int32_t selectedKindIndex_ = 0;
	uint64_t nextModelId_ = 1;

	void ImGuiMaterialEdit(NemoEngine::SubMesh& subMesh);
	void ImGuiSpriteMaterialEdit(NemoEngine::Sprite& sprite);
	void PlayPadButtonSounds();
	SpawnedModel CreateSpawnedModel(ModelKind kind);
	const char* GetModelKindName(ModelKind kind) const;
};

