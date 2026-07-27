#include "CG2Demo.h"
#include <format>

using namespace NemoEngine;

namespace {
constexpr size_t ToIndex(ModelKind kind) {
	return static_cast<size_t>(kind);
}

constexpr std::array<const char*, static_cast<size_t>(ModelKind::Count)> kModelKindNames = {
	"Sphere",
	"Quad",
	"Teapot",
	"Bunny",
	"MultiMesh",
	"Suzanne",
};

constexpr std::array<const char*, 3> kLightingNames = {
	"None",
	"Lambert",
	"Half Lambert",
};

constexpr std::array<const char*, 3> kLightingPSONames = {
	"OpaqueNoLighting",
	"OpaqueLambert",
	"Opaque",
};
}

void CG2Demo::Initialize() {
	uvChecker_ = TextureLoad("resources/Textures/uvChecker.png");

	modelTemplates_[ToIndex(ModelKind::Sphere)] = CreatePrimitiveModel(PrimitiveType::Sphere);
	modelTemplates_[ToIndex(ModelKind::Sphere)].subMeshes_[0].texture = uvChecker_;
	modelTemplates_[ToIndex(ModelKind::Sphere)].subMeshes_[0].material.enableLighting = true;

	modelTemplates_[ToIndex(ModelKind::Quad)] = CreatePrimitiveModel(PrimitiveType::Quad);
	modelTemplates_[ToIndex(ModelKind::Quad)].subMeshes_[0].texture = uvChecker_;
	modelTemplates_[ToIndex(ModelKind::Quad)].subMeshes_[0].material.enableLighting = true;
	modelTemplates_[ToIndex(ModelKind::Teapot)] = ModelLoad("resources/teapot.obj");
	modelTemplates_[ToIndex(ModelKind::Bunny)] = ModelLoad("resources/bunny.obj");
	modelTemplates_[ToIndex(ModelKind::MultiMesh)] = ModelLoad("resources/multiMesh.obj");
	modelTemplates_[ToIndex(ModelKind::Suzanne)] = ModelLoad("resources/suzanne.obj");
}


void CG2Demo::Update() {
#ifdef USE_IMGUI
	ImGui::Begin("CG2Demo");

	ImGui::Combo("Model Type", &selectedKindIndex_, kModelKindNames.data(), static_cast<int>(kModelKindNames.size()));
	if (ImGui::Button("Create")) {
		const ModelKind kind = static_cast<ModelKind>(selectedKindIndex_);
		SpawnedModel model{};
		model.id = nextModelId_++;
		model.kind = kind;
		model.name = std::format("{} {:02}", GetModelKindName(kind), model.id);
		model.model = modelTemplates_[ToIndex(kind)];
		model.transform = {};
		model.rotateEdit = {};
		model.isAlive = true;
		models_.push_back(std::move(model));
	}

	for (SpawnedModel& model : models_) {
		ImGui::PushID(static_cast<int>(model.id));
		if (ImGui::CollapsingHeader(model.name.c_str())) {
			ImGuiUtility::EditTransform(model.transform, model.rotateEdit, "");
			if (ImGui::Button("Delete")) {
				model.isAlive = false;
			}

			int32_t index = 0;
			for (SubMesh& mesh : model.model.subMeshes_) {
				ImGui::PushID(static_cast<int>(index));
				ImGuiMaterialEdit(mesh);
				index++;
				ImGui::PopID();
			}
		}

		ImGui::PopID();


	}

	std::erase_if(models_, [](const SpawnedModel& model) {
		return !model.isAlive;
	});


	if (ImGui::CollapsingHeader("Light")) {
		ImGui::ColorEdit4("LightColor", &directionalLight_.color_.x);
		ImGui::SliderFloat3("LightDirection", &directionalLight_.direction_.x, -1.0f, 1.0f);
		ImGui::DragFloat("LightIntensity", &directionalLight_.intensity_, 0.02f);
	}

	ImGui::End();
#endif // USE_IMGUI

}


void CG2Demo::Draw() {

	for (SpawnedModel& model : models_) {
		DrawModel(model.model, model.transform);
	}
}

const char* CG2Demo::GetModelKindName(ModelKind kind) const {
	return kModelKindNames[ToIndex(kind)];
}


//課題の形に調整(再利用性低)
void CG2Demo::ImGuiMaterialEdit(NemoEngine::SubMesh& subMesh) {
	const bool hasUV = subMesh.meshHandle.GetHandle()->vertexLayout_ == NemoEngine::VertexLayout::PositionUVNormal;

	if (ImGui::CollapsingHeader("Material")) {
		if (hasUV) {
			ImGuiUtility::EditUVTransform2D(subMesh.material.uvTransform, "");

			int32_t selectedLighting = 2;
			for (int32_t i = 0; i < static_cast<int32_t>(kLightingPSONames.size()); ++i) {
				if (subMesh.material.psoName == kLightingPSONames[i]) {
					selectedLighting = i;
					break;
				}
			}

			if (ImGui::Combo("Lighting", &selectedLighting, kLightingNames.data(), static_cast<int>(kLightingNames.size()))) {
				subMesh.material.psoName = kLightingPSONames[selectedLighting];
			}
		} else {
			bool enableLighting = subMesh.material.enableLighting != 0;
			if (ImGui::Checkbox("enableLighting", &enableLighting)) {
				subMesh.material.enableLighting = enableLighting ? 1 : 0;
			}
		}

		ImGui::ColorEdit4("Color", &subMesh.material.color.x);
	}
}
