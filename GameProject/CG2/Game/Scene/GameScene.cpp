#include "GameScene.h"
#include <NemoEngine/NemoEngine.h>
#include <algorithm>
#include <cassert>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

void GameScene::SelectModel(size_t index) {
	models_[index] = modelSources_[modelChoices_[index]];
	if (modelTextureChoices_[index] > 0) {
		models_[index].SetTextureForAllSubMeshes(textures_[modelTextureChoices_[index] - 1]);
	}
}

void GameScene::SelectParticleModel() {
	constexpr int sourceIndices[] = { 2, 0, 5 };
	particleEmitter_.SetModel(modelSources_[sourceIndices[particleModelChoice_]]);
	particleEmitter_.SetTextureForAllSubMeshes(textures_[particleTextureChoice_]);
}

void GameScene::Initialize() {
	modelSources_[0] = CreatePrimitiveModel(PrimitiveType::Cube);
	modelSources_[1] = CreatePrimitiveModel(PrimitiveType::Sphere);
	modelSources_[2] = CreatePrimitiveModel(PrimitiveType::Quad);
	modelSources_[3] = CreatePrimitiveModel(PrimitiveType::Triangle);
	modelSources_[4] = CreatePrimitiveModel(PrimitiveType::Cylinder);
	modelSources_[5] = ModelLoad("resources/Models/Weapon/PlayerWeapon.obj");
	for (Model& model : modelSources_) {
		for (size_t mesh = 0; mesh < model.GetSubMeshCount(); ++mesh) {
			model.GetMaterial(mesh).enableLighting = true;
		}
	}
	textures_ = { GetWhiteTexture1x1(), TextureLoad("resources/Textures/star.png"),
		TextureLoad("resources/Models/Weapon/wepon.png") };
	for (size_t i = 0; i < models_.size(); ++i) {
		SelectModel(i);
	}
	modelTransforms_[0].translate = { -2.0f, 0.0f, 0.0f };
	modelTransforms_[1].translate = { 2.0f, 0.0f, 0.0f };
	models_[0].GetMaterial(0).color = { 0.3f, 0.8f, 1.0f, 1.0f };
	models_[1].GetMaterial(0).color = { 1.0f, 0.4f, 0.5f, 1.0f };

	sprite_.SetTexture(textures_[spriteTextureChoice_]);
	sprite_.GetTransform().scale = { 160.0f, 160.0f };
	const Vector2 resolution = GetResolution();
	sprite_.GetTransform().position = { resolution.x * 0.8f, resolution.y * 0.75f };

	SelectParticleModel();
	particleEmitter_.GetTransform().translate = { 0.0f, -1.0f, 1.0f };
	auto& spawn = particleEmitter_.GetSpawnSettings();
	spawn.localOffset = Vector3Parameter::Range({ -0.7f, -0.2f, -0.2f }, { 0.7f, 0.2f, 0.2f });
	spawn.velocity = Vector3Parameter::Range({ -0.5f, 0.5f, -0.5f }, { 0.5f, 1.5f, 0.5f });
	spawn.startScale = Vector3Parameter::Fixed({ 0.2f, 0.2f, 0.2f });
	spawn.endScale = Vector3Parameter::Fixed({});
	spawn.angularVelocity = Vector3Parameter::Range({ 0.0f, 0.0f, -2.0f }, { 0.0f, 0.0f, 2.0f });
	spawn.startColor = Vector4Parameter::Fixed(startColor_);
	spawn.endColor = Vector4Parameter::Fixed(endColor_);
	spawn.lifetime = FloatParameter::Range(2.0f, 4.0f);
	assert(spawn.IsValid());
	particleEmitter_.Emit(32);
	fields_[0].center = { 0.0f, 1.0f, 1.0f };
	fields_[0].radius = 2.0f;
	fields_[0].windAcceleration = { 1.0f, 0.0f, 0.0f };
	fields_[1].center = { 0.0f, 4.0f, 1.0f };
	fields_[1].radius = 0.7f;
	beam_.start = { -3.5f, 1.8f, -0.5f };
	beam_.end = { 3.5f, 1.8f, -0.5f };
}

#ifdef USE_IMGUI
namespace {
void EditTransform(Transform& transform, Vector3& rotation) {
	ImGui::DragFloat3("Position", &transform.translate.x, 0.05f);
	ImGui::DragFloat3("Scale", &transform.scale.x, 0.02f, 0.01f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
	if (ImGui::DragFloat3("Rotation (rad)", &rotation.x, 0.02f)) {
		transform.rotation = QuaternionMath::FromEuler(rotation);
	}
}

void EditParameter(const char* label, FloatParameter& parameter, float minimum = -100.0f) {
	ImGui::PushID(label);
	ImGui::TextUnformatted(label);
	ImGui::SameLine();
	if (ImGui::Checkbox("Random", &parameter.random)) {
		if (parameter.random) {
			parameter.min = parameter.fixed;
			parameter.max = parameter.fixed;
		} else {
			parameter.fixed = parameter.min;
		}
	}
	if (parameter.random) {
		ImGui::DragFloat("Min", &parameter.min, 0.02f, minimum, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Max", &parameter.max, 0.02f, parameter.min, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		parameter.max = (std::max)(parameter.min, parameter.max);
	} else {
		ImGui::DragFloat("Value", &parameter.fixed, 0.02f, minimum, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
	}
	ImGui::PopID();
}

void EditParameter(const char* label, Vector3Parameter& parameter, float minimum = -100.0f) {
	if (ImGui::TreeNode(label)) {
		EditParameter("X", parameter.x, minimum);
		EditParameter("Y", parameter.y, minimum);
		EditParameter("Z", parameter.z, minimum);
		ImGui::TreePop();
	}
}

void EditMaterial(Model& model, size_t index) {
	Material& material = model.GetMaterial(index);
	const VertexLayout layout = model.GetVertexLayout(index);
	const Surface* surface = &GetSurface(SurfaceUV::HalfLambert);
	if (const auto* surfaceUV = std::get_if<SurfaceUV>(&material.GetDrawSelection())) {
		surface = &GetSurface(*surfaceUV);
	} else if (const auto* surfaceNoUV = std::get_if<SurfaceNoUV>(&material.GetDrawSelection())) {
		surface = &GetSurface(*surfaceNoUV);
	}
	if (ImGui::BeginCombo("Surface", surface->GetName().data())) {
		if (layout == VertexLayout::PositionUVNormal) {
			for (SurfaceUV choice : kSurfaceUVChoices) {
				const Surface& candidate = GetSurface(choice);
				if (ImGui::Selectable(candidate.GetName().data(), surface == &candidate)) {
					material.SetSurface(choice);
					surface = &candidate;
				}
			}
		} else {
			for (SurfaceNoUV choice : kSurfaceNoUVChoices) {
				const Surface& candidate = GetSurface(choice);
				if (ImGui::Selectable(candidate.GetName().data(), surface == &candidate)) {
					material.SetSurface(choice);
					surface = &candidate;
				}
			}
		}
		ImGui::EndCombo();
	}
	constexpr const char* alphaNames[] = { "Opaque", "Masked", "Blend" };
	for (int i = 0; i < 3; ++i) {
		const AlphaMode mode = static_cast<AlphaMode>(i);
		ImGui::BeginDisabled(!surface->Supports(layout, mode));
		if (ImGui::RadioButton(alphaNames[i], material.alphaMode == mode)) {
			material.alphaMode = mode;
		}
		ImGui::EndDisabled();
		ImGui::SameLine();
	}
	ImGui::NewLine();
	ImGui::BeginDisabled(material.alphaMode != AlphaMode::kBlend);
	int blend = static_cast<int>(material.blendMode);
	if (ImGui::Combo("Blend", &blend, "Normal\0Add\0Subtract\0Multiply\0Screen\0")) {
		material.blendMode = surface->ResolveBlendMode(layout, static_cast<BlendMode>(blend));
	}
	ImGui::EndDisabled();
	ImGui::ColorEdit4("Color / Alpha", &material.color.x);
	bool lighting = material.enableLighting != 0;
	if (ImGui::Checkbox("Lighting", &lighting)) {
		material.enableLighting = lighting;
	}
	if (layout == VertexLayout::PositionUVNormal) {
		ImGui::DragFloat2("UV scale", &material.uvTransform.scale.x, 0.02f);
		ImGui::DragFloat2("UV offset", &material.uvTransform.position.x, 0.01f);
		ImGui::DragFloat("UV rotation (rad)", &material.uvTransform.rotation, 0.02f);
	}
}
}
#endif

void GameScene::DrawDemoUI() {
#ifdef USE_IMGUI
	ImGui::SetNextWindowSize({ 420.0f, 620.0f }, ImGuiCond_FirstUseEver);
	ImGui::Begin("CG2 Demo");
	ImGui::Text("FPS: %.1f | F3: debug camera", GetFPS());
	if (ImGui::BeginTabBar("Demo tabs")) {
		if (ImGui::BeginTabItem("Models")) {
			for (size_t i = 0; i < models_.size(); ++i) {
				ImGui::PushID(static_cast<int>(i));
				ImGui::Separator();
				ImGui::Text("Object %d", static_cast<int>(i + 1));
				ImGui::Checkbox("Visible", &modelVisible_[i]);
				bool changed = ImGui::Combo("Model", &modelChoices_[i], "Cube\0Sphere\0Quad\0Triangle\0Cylinder\0Weapon\0");
				changed |= ImGui::Combo("Texture", &modelTextureChoices_[i], "Original\0White\0Star\0Weapon\0");
				if (changed) {
					SelectModel(i);
				}
				EditTransform(modelTransforms_[i], modelRotations_[i]);
				for (size_t mesh = 0; mesh < models_[i].GetSubMeshCount(); ++mesh) {
					ImGui::PushID(static_cast<int>(mesh));
					if (ImGui::TreeNode("Material", "Submesh %d material", static_cast<int>(mesh))) {
						EditMaterial(models_[i], mesh);
						ImGui::TreePop();
					}
					ImGui::PopID();
				}
				ImGui::PopID();
			}
			ImGui::TextWrapped("Move the objects over each other to compare blending. Changing Model / Texture resets materials.");
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Sprite")) {
			ImGui::Checkbox("Visible", &spriteVisible_);
			if (ImGui::Combo("Texture", &spriteTextureChoice_, "White\0Star\0Weapon\0")) {
				sprite_.SetTexture(textures_[spriteTextureChoice_]);
				cropEnabled_ = false;
			}
			auto& transform = sprite_.GetTransform();
			ImGui::DragFloat2("Position", &transform.position.x, 1.0f);
			ImGui::DragFloat2("Size", &transform.scale.x, 1.0f, 1.0f, 4096.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragFloat("Rotation (rad)", &transform.rotation, 0.02f);
			ImGui::ColorEdit4("Color / Alpha", &sprite_.material_.color.x);
			Vector2 anchor = sprite_.GetAnchorPoint();
			if (ImGui::DragFloat2("Anchor", &anchor.x, 0.01f)) {
				sprite_.SetAnchorPoint(anchor);
			}
			bool flipX = sprite_.IsFlipHorizontal();
			bool flipY = sprite_.IsFlipVertical();
			ImGui::Checkbox("Flip X", &flipX);
			ImGui::SameLine();
			ImGui::Checkbox("Flip Y", &flipY);
			sprite_.SetFlipHorizontal(flipX);
			sprite_.SetFlipVertical(flipY);
			const auto metadata = sprite_.GetTextureMetadata();
			if (metadata) {
				ImGui::Text("Image: %u x %u | Mips: %u", metadata->width, metadata->height, metadata->mipLevels);
				ImGui::Checkbox("Crop (pixels)", &cropEnabled_);
				if (cropEnabled_) {
					const Vector2 fullSize = { static_cast<float>(metadata->width), static_cast<float>(metadata->height) };
					SpriteTextureRect rect = sprite_.GetTextureRect().value_or(SpriteTextureRect{ {}, fullSize });
					ImGui::DragFloat2("Top left", &rect.topLeft.x, 1.0f);
					ImGui::DragFloat2("Crop size", &rect.size.x, 1.0f);
					rect.topLeft.x = std::clamp(rect.topLeft.x, 0.0f, fullSize.x - 1.0f);
					rect.topLeft.y = std::clamp(rect.topLeft.y, 0.0f, fullSize.y - 1.0f);
					rect.size.x = std::clamp(rect.size.x, 1.0f, fullSize.x - rect.topLeft.x);
					rect.size.y = std::clamp(rect.size.y, 1.0f, fullSize.y - rect.topLeft.y);
					sprite_.SetTextureRect(rect.topLeft, rect.size);
				} else {
					sprite_.ClearTextureRect();
				}
			}
			if (ImGui::Button("Fit size to texture / crop")) {
				sprite_.SetSizeToTexture();
			}
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Particles")) {
			ImGui::Checkbox("Visible", &particlesVisible_);
			ImGui::Checkbox("Simulate", &simulate_);
			ImGui::SameLine();
			ImGui::Checkbox("Auto emit", &autoEmit_);
			ImGui::Checkbox("Debug bounds", &showBounds_);
			ImGui::Text("Alive: %zu / %zu | Add blend", particleEmitter_.GetParticles().size(), particleEmitter_.GetMaxParticles());
			bool changed = ImGui::Combo("Model", &particleModelChoice_, "Quad\0Cube\0Weapon\0");
			changed |= ImGui::Combo("Texture", &particleTextureChoice_, "White\0Star\0Weapon\0");
			if (changed) {
				SelectParticleModel();
			}
			bool billboard = particleEmitter_.IsBillboard();
			if (ImGui::Checkbox("Billboard", &billboard)) {
				particleEmitter_.SetIsBillboard(billboard);
			}
			EditTransform(particleEmitter_.GetTransform(), emitterRotation_);
			int capacity = static_cast<int>(particleEmitter_.GetMaxParticles());
			if (ImGui::SliderInt("Capacity", &capacity, 1, 2048)) {
				particleEmitter_.SetMaxParticles(static_cast<size_t>(capacity));
			}
			ImGui::SliderInt("Emit count", &emitCount_, 1, 128);
			ImGui::SliderFloat("Interval (sec)", &emitInterval_, 0.02f, 2.0f);
			auto& spawn = particleEmitter_.GetSpawnSettings();
			if (ImGui::CollapsingHeader("Spawn settings")) {
				ImGui::TextWrapped("Changes apply to newly emitted particles. Rotation / spin use radians.");
				EditParameter("Spawn offset / range", spawn.localOffset);
				EditParameter("Velocity", spawn.velocity);
				EditParameter("Start scale", spawn.startScale, 0.0f);
				EditParameter("End scale", spawn.endScale, 0.0f);
				EditParameter("Rotation", spawn.rotationEuler);
				EditParameter("Angular velocity", spawn.angularVelocity);
				EditParameter("Lifetime", spawn.lifetime, 0.01f);
				ImGui::ColorEdit4("Start color", &startColor_.x);
				ImGui::ColorEdit4("End color", &endColor_.x);
			}
			spawn.startColor = Vector4Parameter::Fixed(startColor_);
			spawn.endColor = Vector4Parameter::Fixed(endColor_);
			assert(spawn.IsValid());
			if (ImGui::Button("Emit now")) {
				particleEmitter_.Emit(static_cast<size_t>(emitCount_));
			}
			ImGui::SameLine();
			if (ImGui::Button("Clear")) {
				particleEmitter_.Clear();
			}
			if (ImGui::CollapsingHeader("Fields (wind / kill)")) {
				for (size_t i = 0; i < fields_.size(); ++i) {
					ImGui::PushID(static_cast<int>(i));
					ImGui::Separator();
					ImGui::Text("Field %d", static_cast<int>(i + 1));
					ImGui::Checkbox("Wind", &fields_[i].windEnabled);
					ImGui::SameLine();
					ImGui::Checkbox("Kill", &fields_[i].killEnabled);
					ImGui::DragFloat3("Center", &fields_[i].center.x, 0.05f);
					ImGui::DragFloat("Radius", &fields_[i].radius, 0.05f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
					ImGui::DragFloat3("Acceleration", &fields_[i].windAcceleration.x, 0.05f);
					ImGui::PopID();
				}
			}
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Beam")) {
			ImGui::Checkbox("Visible", &beamVisible_);
			ImGui::DragFloat3("Start", &beam_.start.x, 0.05f);
			ImGui::DragFloat3("End", &beam_.end.x, 0.05f);
			ImGui::DragFloat("Width (including glow)", &beam_.width, 0.01f, 0.02f, 3.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::ColorEdit4("Beam color / Alpha", &beam_.color.x);
			ImGui::SliderFloat("Intensity", &beam_.intensity, 0.0f, 5.0f);
			ImGui::SliderFloat("Flow speed", &beam_.scrollSpeed, -5.0f, 5.0f);
			ImGui::TextWrapped("Camera-facing beam with a white core, soft glow and moving energy. Opaque objects occlude it. Bloom is not required.");
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}
	ImGui::End();
#endif
}

void GameScene::Update() {
	DrawDemoUI();
	if (!simulate_) {
		return;
	}
	const float deltaTime = GetDeltaTime();
	particleEmitter_.Update(deltaTime, fields_);
	if (autoEmit_) {
		emitTimer_ += deltaTime;
		if (emitTimer_ >= emitInterval_) {
			particleEmitter_.Emit(static_cast<size_t>(emitCount_));
			emitTimer_ = 0.0f;
		}
	}
}

void GameScene::Draw() {
	if (beamVisible_) {
		DrawBeam(beam_);
	}
	for (size_t i = 0; i < models_.size(); ++i) {
		if (modelVisible_[i]) {
			models_[i].Draw(modelTransforms_[i]);
		}
	}
	if (spriteVisible_) {
		sprite_.Draw();
	}
	if (particlesVisible_) {
		DrawParticleEmitter(particleEmitter_);
	}
	if (showBounds_) {
		particleEmitter_.DrawDebug();
		for (const ParticleField& field : fields_) {
			if (field.windEnabled || field.killEnabled) {
				field.DrawDebug();
			}
		}
	}
}
