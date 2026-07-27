#pragma once
#include "Engine/NemoEngine.h"
#include <array>
#include <cstdint>
#include <vector>
#include <string>

enum class ModelKind {
	Sphere,
	Quad,
	Teapot,
	Bunny,
	MultiMesh,
	Suzanne,
	Count
};

struct SpawnedModel {
	uint64_t id;
	ModelKind kind; 
	std::string name;
	NemoEngine::Model model;
	NemoEngine::Transform transform;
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
	std::array<NemoEngine::Model, static_cast<size_t>(ModelKind::Count)> modelTemplates_;

	std::vector<SpawnedModel> models_;
	int32_t selectedKindIndex_ = 0;
	uint64_t nextModelId_ = 1;

	void ImGuiMaterialEdit(NemoEngine::SubMesh& subMesh);
	const char* GetModelKindName(ModelKind kind) const;
};

