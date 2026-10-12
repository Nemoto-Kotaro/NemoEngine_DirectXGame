#include "GameScene.h"
#include "Game/Bootstrap/InitializeGame.h"
#include <NemoEngine/Core/Utility/Easing/Easing.h>
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

#ifdef USE_IMGUI
namespace {

constexpr AlphaMode kAlphaModes[] = { AlphaMode::kOpaque, AlphaMode::kMasked, AlphaMode::kBlend };
constexpr const char* kAlphaNames[] = { "Opaque", "Masked", "Blend" };
constexpr BlendMode kBlendModes[] = {
	BlendMode::kNormal, BlendMode::kAdd, BlendMode::kSubtract,
	BlendMode::kMultiply, BlendMode::kScreen
};
constexpr const char* kBlendNames[] = { "Normal", "Add", "Subtract", "Multiply", "Screen" };

const char* AlphaName(AlphaMode mode) {
	for (size_t i = 0; i < std::size(kAlphaModes); ++i) {
		if (kAlphaModes[i] == mode) return kAlphaNames[i];
	}
	return "Unknown";
}

const char* BlendName(BlendMode mode) {
	for (size_t i = 0; i < std::size(kBlendModes); ++i) {
		if (kBlendModes[i] == mode) return kBlendNames[i];
	}
	return "Unknown";
}

const Surface* SelectedSurface(const Material& material, VertexLayout layout) {
	const auto& selection = material.GetDrawSelection();
	if (const auto* uv = std::get_if<SurfaceUV>(&selection)) return &GetSurface(*uv);
	if (const auto* noUV = std::get_if<SurfaceNoUV>(&selection)) return &GetSurface(*noUV);
	return layout == VertexLayout::PositionNormal
		? &GetSurface(SurfaceNoUV::HalfLambert)
		: &GetSurface(SurfaceUV::HalfLambert);
}

void EditModelMaterial(Model& model, size_t index) {
	Material& material = model.GetMaterial(index);
	const VertexLayout layout = model.GetVertexLayout(index);
	const Surface* surface = SelectedSurface(material, layout);
	const char* currentSurface = surface->GetName().data();

	if (ImGui::BeginCombo("Surface", currentSurface)) {
		if (layout == VertexLayout::PositionUVNormal) {
			for (SurfaceUV choice : kSurfaceUVChoices) {
				const Surface& candidate = GetSurface(choice);
				const bool selected = std::get_if<SurfaceUV>(&material.GetDrawSelection()) != nullptr
					&& *std::get_if<SurfaceUV>(&material.GetDrawSelection()) == choice;
				if (ImGui::Selectable(candidate.GetName().data(), selected)) material.SetSurface(choice);
			}
		} else if (layout == VertexLayout::PositionNormal) {
			for (SurfaceNoUV choice : kSurfaceNoUVChoices) {
				const Surface& candidate = GetSurface(choice);
				const bool selected = std::get_if<SurfaceNoUV>(&material.GetDrawSelection()) != nullptr
					&& *std::get_if<SurfaceNoUV>(&material.GetDrawSelection()) == choice;
				if (ImGui::Selectable(candidate.GetName().data(), selected)) material.SetSurface(choice);
			}
		}
		ImGui::EndCombo();
	}

	surface = SelectedSurface(material, layout);
	if (surface) {
		if (ImGui::BeginCombo("Alpha", AlphaName(material.alphaMode))) {
			for (size_t i = 0; i < std::size(kAlphaModes); ++i) {
				const bool supported = surface->Supports(layout, kAlphaModes[i]);
				ImGui::BeginDisabled(!supported);
				if (ImGui::Selectable(kAlphaNames[i], material.alphaMode == kAlphaModes[i])) {
					material.alphaMode = kAlphaModes[i];
					material.blendMode = BlendMode::kNormal;
				}
				ImGui::EndDisabled();
			}
			ImGui::EndCombo();
		}

		const bool blendEnabled = material.alphaMode == AlphaMode::kBlend;
		ImGui::BeginDisabled(!blendEnabled);
		if (ImGui::BeginCombo("Blend mode", BlendName(material.blendMode))) {
			for (size_t i = 0; i < std::size(kBlendModes); ++i) {
				const bool supported = surface->Supports(layout, kBlendModes[i]);
				ImGui::BeginDisabled(!supported);
				if (ImGui::Selectable(kBlendNames[i], material.blendMode == kBlendModes[i])) {
					material.blendMode = kBlendModes[i];
				}
				ImGui::EndDisabled();
			}
			ImGui::EndCombo();
		}
		ImGui::EndDisabled();
	} else {
		ImGui::TextUnformatted("Select a Surface to edit Alpha and Blend mode.");
	}
	ImGui::ColorEdit4("Color", &material.color.x);
}

void EditModel(const char* label, Object3D& object) {
	ImGui::PushID(label);
	ImGui::SeparatorText(label);
	ImGui::DragFloat3("Position", &object.GetTransform().translate.x, 0.1f);
	if (object.HasVisual()) EditModelMaterial(object.GetModel(), 0);
	ImGui::PopID();
}

} // namespace
#endif


void GameScene::Initialize() {
	model.LoadModel("resources/Models/Weapon/PlayerWeapon.obj");
	model.GetModel().GetMaterial(0).color = { 1.0f, 0.45f, 0.2f, 0.3f };
	model.GetTransform().scale = { 2.5f, 2.5f, 2.5f };
	model1.LoadModel("resources/Models/Weapon/PlayerWeapon.obj");
	model1.GetModel().GetMaterial(0).color = { 1.0f, 0.45f, 0.2f, 0.3f };
	model1.GetTransform().scale = { 3.5f, 3.5f, 3.5f };
	model1.GetTransform().translate = { 4.0f, 0.0f, 0.0f };

	sprite_.LoadTexture("resources/Textures/star.png");
	const Vector2 resolution = GetResolution();
	sprite_.GetTransform().scale = { 160.0f, 160.0f };
	sprite_.GetTransform().position = { resolution.x * 0.75f, resolution.y * 0.5f };
}

void GameScene::Update() {
#ifdef USE_IMGUI
	ImGui::Begin("GameScene Material");
	EditModel("Model 1", model);
	EditModel("Model 2", model1);
	ImGui::End();
#endif
}

void GameScene::PostUpdate() {
	
}

void GameScene::Draw() {
	model.Draw();
	model1.Draw();
	sprite_.Draw();
}

