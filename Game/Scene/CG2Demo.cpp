#include "CG2Demo.h"
#include <format>

using namespace NemoEngine;

namespace {
	constexpr size_t ToIndex(ModelKind kind) {
		return static_cast<size_t>(kind);
	}

	constexpr std::array<const char*, static_cast<size_t>(ModelKind::Count)> kModelKindNames = {
		"Sphere",
		"Plane",
		"Teapot",
		"Bunny",
		"MultiMaterial",
		"Suzanne",
		"Sprite",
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
#ifdef _DEBUG
	SetActiveCamera(&debugCamera_);
#endif // _DEBUG


	uvChecker_ = TextureLoad("resources/Textures/uvChecker.png");
	spriteTemplate_.texture_ = uvChecker_;
	// 動作確認用。後でボタンごとに好きな音声ファイルへ差し替えられる。
	padAButtonSound_ = SoundLoad("resources/Sounds/www.mp3");
	padBButtonSound_ = SoundLoad("resources/Sounds/ti-nn.mp3");
	padXButtonSound_ = SoundLoad("resources/Sounds/yay.mp3");
	padYButtonSound_ = SoundLoad("resources/Sounds/koto.mp3");
	padLeftShoulderSound_ = SoundLoad("resources/Sounds/go-nn.wav");
	padRightShoulderSound_ = SoundLoad("resources/Sounds/gatya.wav");
	padLeftTriggerSound_ = SoundLoad("resources/Sounds/boom.wav");
	padRightTriggerSound_ = SoundLoad("resources/Sounds/bakunn.wav");

	modelTemplates_[ToIndex(ModelKind::Sphere)] = CreatePrimitiveModel(PrimitiveType::Sphere);
	modelTemplates_[ToIndex(ModelKind::Sphere)].subMeshes_[0].texture = uvChecker_;
	modelTemplates_[ToIndex(ModelKind::Sphere)].subMeshes_[0].material.enableLighting = true;

	modelTemplates_[ToIndex(ModelKind::Plane)] = ModelLoad("resources/plane.obj");
	modelTemplates_[ToIndex(ModelKind::Teapot)] = ModelLoad("resources/teapot.obj");
	modelTemplates_[ToIndex(ModelKind::Bunny)] = ModelLoad("resources/bunny.obj");
	modelTemplates_[ToIndex(ModelKind::MultiMesh)] = ModelLoad("resources/multiMaterial.obj");
	modelTemplates_[ToIndex(ModelKind::Suzanne)] = ModelLoad("resources/suzanne.obj");

	// 課題の初期配置: Plane 1つと、左上から画面中央までを覆うSprite 1つ。
	models_.push_back(CreateSpawnedModel(ModelKind::Plane));
	SpawnedModel initialSprite = CreateSpawnedModel(ModelKind::Sprite);
	initialSprite.spriteTransform = { {640.0f, 360.0f}, 0.0f, {320.0f, 180.0f} };
	models_.push_back(std::move(initialSprite));
}


void CG2Demo::Update() {
	PlayPadButtonSounds();

#ifdef USE_IMGUI
	ImGui::Begin("CG2Demo");

	ImGui::Combo("Model Type", &selectedKindIndex_, kModelKindNames.data(), static_cast<int>(kModelKindNames.size()));
	if (ImGui::Button("Create")) {
		const ModelKind kind = static_cast<ModelKind>(selectedKindIndex_);
		models_.push_back(CreateSpawnedModel(kind));
	}

	for (SpawnedModel& model : models_) {
		ImGui::PushID(static_cast<int>(model.id));
		if (ImGui::CollapsingHeader(model.name.c_str())) {
			if (model.kind == ModelKind::Sprite) {
				ImGuiUtility::EditTransform2D(model.spriteTransform, "");
			} else {
				ImGuiUtility::EditTransform(model.transform, model.rotateEdit, "");
			}
			if (ImGui::Button("Delete")) {
				model.isAlive = false;
			}

			if (model.kind == ModelKind::Sprite) {
				ImGuiSpriteMaterialEdit(model.sprite);
			} else {
				int32_t index = 0;
				for (SubMesh& mesh : model.model.subMeshes_) {
					ImGui::PushID(static_cast<int>(index));
					ImGuiMaterialEdit(mesh);
					index++;
					ImGui::PopID();
				}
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

	if (ImGui::CollapsingHeader("Pad Sound Volume")) {
		ImGui::SliderFloat("A", &padAButtonVolume_, 0.0f, 1.0f);
		ImGui::SliderFloat("B", &padBButtonVolume_, 0.0f, 1.0f);
		ImGui::SliderFloat("X", &padXButtonVolume_, 0.0f, 1.0f);
		ImGui::SliderFloat("Y", &padYButtonVolume_, 0.0f, 1.0f);
		ImGui::SliderFloat("Left Shoulder", &padLeftShoulderVolume_, 0.0f, 1.0f);
		ImGui::SliderFloat("Right Shoulder", &padRightShoulderVolume_, 0.0f, 1.0f);
		ImGui::SliderFloat("Left Trigger", &padLeftTriggerVolume_, 0.0f, 1.0f);
		ImGui::SliderFloat("Right Trigger", &padRightTriggerVolume_, 0.0f, 1.0f);
	}

	ImGui::End();
#endif // USE_IMGUI

}

SpawnedModel CG2Demo::CreateSpawnedModel(ModelKind kind) {
	SpawnedModel model{};
	model.id = nextModelId_++;
	model.kind = kind;
	model.name = std::format("{} {:02}", GetModelKindName(kind), model.id);
	model.transform = {};
	model.spriteTransform = { {128.0f, 128.0f}, 0.0f, {640.0f, 360.0f} };
	model.rotateEdit = {};
	model.isAlive = true;

	if (kind == ModelKind::Sprite) {
		model.sprite = spriteTemplate_;
	} else {
		model.model = modelTemplates_[ToIndex(kind)];
	}

	return model;
}

void CG2Demo::PlayPadButtonSounds() {
	if (IsPadTrigger(PadButton::A)) {
		SoundPlay(padAButtonSound_, padAButtonVolume_);
	}
	if (IsPadTrigger(PadButton::B)) {
		SoundPlay(padBButtonSound_, padBButtonVolume_);
	}
	if (IsPadTrigger(PadButton::X)) {
		SoundPlay(padXButtonSound_, padXButtonVolume_);
	}
	if (IsPadTrigger(PadButton::Y)) {
		SoundPlay(padYButtonSound_, padYButtonVolume_);
	}
	if (IsPadTrigger(PadButton::LeftShoulder)) {
		SoundPlay(padLeftShoulderSound_, padLeftShoulderVolume_);
	}
	if (IsPadTrigger(PadButton::RightShoulder)) {
		SoundPlay(padRightShoulderSound_, padRightShoulderVolume_);
	}
	if (IsPadTrigger(PadButton::LeftTrigger)) {
		SoundPlay(padLeftTriggerSound_, padLeftTriggerVolume_);
	}
	if (IsPadTrigger(PadButton::RightTrigger)) {
		SoundPlay(padRightTriggerSound_, padRightTriggerVolume_);
	}
}


void CG2Demo::Draw() {

	for (SpawnedModel& model : models_) {
		if (model.kind == ModelKind::Sprite) {
			DrawSprite(model.sprite, model.spriteTransform);
		} else {
			DrawModel(model.model, model.transform);
		}
	}
}

const char* CG2Demo::GetModelKindName(ModelKind kind) const {
	return kModelKindNames[ToIndex(kind)];
}


//課題の形に調整(再利用性低)
void CG2Demo::ImGuiMaterialEdit(NemoEngine::SubMesh& subMesh) {
#ifdef USE_IMGUI

	const bool hasUV = subMesh.meshHandle.GetHandle()->vertexLayout_ == NemoEngine::VertexLayout::PositionUVNormal;
	ImGui::Indent();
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

	ImGui::Unindent();
#endif // USE_IMGUI
}

void CG2Demo::ImGuiSpriteMaterialEdit(NemoEngine::Sprite& sprite) {
#ifdef USE_IMGUI
	ImGui::Indent();
	ImGuiUtility::EditMaterial(sprite.material_, "Material");
	ImGui::Unindent();
#endif // USE_IMGUI
}
