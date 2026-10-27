#include "GameUI.h"
#include <NemoEngine/NemoEngine.h>
#include <algorithm>
#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

///==========================
// UI：画像の初期化・描画
///==========================

void UI::Initialize(const std::string& texturePath) {
	Initialize(TextureLoad(texturePath));
}

void UI::Initialize(Texture texture) {
	sprite_.SetTexture(texture);
	sprite_.SetAnchorPoint({0.5f, 0.5f});
}

void UI::Draw(const Layout* parent) {
	Transform2D transform;
	transform.position = {layout_.position.x, layout_.position.y};
	transform.scale = {layout_.size.x * layout_.scale, layout_.size.y * layout_.scale};
	if (parent) {
		transform.position = {parent->position.x + layout_.position.x * parent->scale, parent->position.y + layout_.position.y * parent->scale};
		transform.scale.x *= parent->scale;
		transform.scale.y *= parent->scale;
	}

	DrawSprite(sprite_, transform);
}

///==========================
// GaugeUI：初期化・更新・描画
///==========================

void GaugeUI::Initialize() {
	UI::Initialize(GetWhiteTexture1x1());
	ratio_ = 1.0f;
	damageRatio_ = 1.0f;
	damageWaitTimer_ = 0.0f;
}

void GaugeUI::Update(float ratio, bool isDamageTrailEnabled) {
	ratio = std::clamp(ratio, 0.0f, 1.0f);
	if (ratio < ratio_) {
		damageWaitTimer_ = settings_.damageWaitTime;
	}

	ratio_ = ratio;
	if (!isDamageTrailEnabled || ratio >= damageRatio_) {
		damageRatio_ = ratio;
		damageWaitTimer_ = 0.0f;
	} else if (damageWaitTimer_ > 0.0f) {
		damageWaitTimer_ = (std::max)(0.0f, damageWaitTimer_ - GetDeltaTime());
	} else {
		damageRatio_ = (std::max)(ratio, damageRatio_ - settings_.damageSpeed * GetDeltaTime());
	}

}

void GaugeUI::Draw(const Layout& panel, Vector2 referenceSize) {
	const Vector2 panelSize{panel.size.x / referenceSize.x, panel.size.y / referenceSize.y};
	Vector2 factor = panelSize;
	factor.x *= panel.scale;
	factor.y *= panel.scale;
	const Vector2 center{panel.position.x + layout_.position.x * factor.x, panel.position.y + layout_.position.y * factor.y};
	const Vector2 size{layout_.size.x * factor.x * layout_.scale, layout_.size.y * factor.y * layout_.scale};
	auto drawLayer = [&](float ratio, const Vector3& color) {
		if (ratio <= 0.0f) {
			return;
		}

		Transform2D transform;
		transform.position = {center.x - size.x * (1.0f - ratio) * 0.5f, center.y};
		transform.scale = {size.x * ratio, size.y};
		sprite_.material_.color = {color.x, color.y, color.z, 1.0f};
		DrawSprite(sprite_, transform);
	};

	drawLayer(1.0f, settings_.backgroundColor);
	drawLayer(damageRatio_, settings_.damageColor);
	drawLayer(ratio_, settings_.color);
}

///==========================
// GameUI：基本処理
///==========================

void GameUI::Initialize() {
	const Vector2 resolution = GetResolution();
	images_[kPlayerPanel].GetLayout() = {{240.0f, resolution.y - 70.0f, 0.0f}, {520.0f, 189.0f, 0.0f}};
	images_[kBossPanel].GetLayout() = {{resolution.x - 315.0f, resolution.y - 65.0f, 0.0f}, {600.0f, 200.0f, 0.0f}};
	images_[kBossName].GetLayout() = {{0.0f, -45.0f, 0.0f}, {115.0f, 30.0f, 0.0f}};
	images_[kControls].GetLayout() = {{240.0f, resolution.y - 130.0f, 0.0f}, {300.0f, 36.0f, 0.0f}};
	gauges_[kPlayerHp].GetLayout() = {{15.0f, -5.0f, 0.0f}, {290.0f, 24.0f, 0.0f}};
	gauges_[kBossHp].GetLayout() = {{23.0f, -3.0f, 0.0f}, {470.0f, 15.0f, 0.0f}};
	gauges_[kCharge].GetLayout() = {{15.0f, 23.0f, 0.0f}, {298.0f, 6.0f, 0.0f}};
	gauges_[kPlayerHp].GetSettings() = {{0.2f, 0.85f, 0.9f}, {1.0f, 0.95f, 0.75f}, {0.04f, 0.07f, 0.09f}};
	gauges_[kBossHp].GetSettings() = {{1.0f, 0.55f, 0.05f}, {1.0f, 0.9f, 0.65f}, {0.08f, 0.05f, 0.02f}};
	gauges_[kCharge].GetSettings() = {{0.7f, 1.0f, 1.0f}, {0.7f, 1.0f, 1.0f}, {0.04f, 0.07f, 0.09f}};
	images_[kPlayerPanel].Initialize("resources/Textures/UI/PlayerHpChargeFrame.png");
	images_[kBossPanel].Initialize("resources/Textures/UI/BossHpFrame.png");
	images_[kBossName].Initialize("resources/Textures/UI/Title.png");
	images_[kControls].Initialize("resources/Textures/UI/Controls.png");
	for (GaugeUI& gauge : gauges_) {
		gauge.Initialize();
	}

#ifdef USE_IMGUI
	comparisonTextures_[0] = TextureLoad("resources/Textures/UI/PlayerHpChargeFrame.png");
	comparisonTextures_[1] = TextureLoad("resources/Textures/UI/BossHpFrame.png");
	comparisonTextures_[2] = TextureLoad("resources/Textures/UI/ColorReference.png");
	comparisonTextures_[3] = TextureLoad("resources/Models/TileBlock/Tile.png");
#endif
	GlobalVariables(VariableMode::kRegister);
	GlobalVariables(VariableMode::kApply);
}

void GameUI::Update(float playerHp, float bossHp, float charge, bool isBossVisible) {
	GlobalVariables(VariableMode::kApply);
	isBossVisible_ = isBossVisible;
	gauges_[kPlayerHp].Update(playerHp);
	gauges_[kBossHp].Update(bossHp);
	gauges_[kCharge].Update(charge, false);
	DebugImGui();
}

void GameUI::Draw() {
	gauges_[kPlayerHp].Draw(images_[kPlayerPanel].GetLayout(), {520.0f, 189.0f});
	gauges_[kCharge].Draw(images_[kPlayerPanel].GetLayout(), {520.0f, 189.0f});
	if (isBossVisible_) {
		gauges_[kBossHp].Draw(images_[kBossPanel].GetLayout(), {600.0f, 200.0f});
	}

	for (size_t i = 0; i < images_.size(); ++i) {
		if ((i == kBossPanel || i == kBossName) && !isBossVisible_) {
			continue;
		}

		if (i == kBossName) {
			images_[i].Draw(&images_[kBossPanel].GetLayout());
		} else {
			images_[i].Draw();
		}

	}
}

///==========================
// デバッグ
///==========================

void GameUI::DebugImGui() {
#ifdef USE_IMGUI
	if (ImGui::Begin("Game UI")) {
		auto variables = GetGlobalVariables();
		if (ImGui::TreeNode("Frame Color Comparison")) {
			ImGui::TextWrapped("Direct ImGui texture display. Compare with the frames in GameView after the start fade ends.");
			ImGui::Text("ImGui style alpha: %.3f", ImGui::GetStyle().Alpha);
			const std::array<const char*, 4> frameNames = {"Player frame", "Boss frame", "Color reference (opaque)", "Tile texture (same loader)"};
			for (size_t i = 0; i < comparisonTextures_.size(); ++i) {
				ImGui::TextUnformatted(frameNames[i]);
				if (i < 2) {
					const Vector4& color = images_[i].GetSprite().material_.color;
					ImGui::Text("Material RGBA: %.3f, %.3f, %.3f, %.3f", color.x, color.y, color.z, color.w);
				}

				const TextureMetadata& metadata = comparisonTextures_[i].metadata;
				ImGui::Text("Texture: %u x %u / %u mip levels", metadata.width, metadata.height, metadata.mipLevels);
				ImVec2 size{512.0f, 128.0f};
				if (i < 2) {
					size = {images_[i].GetLayout().size.x * images_[i].GetLayout().scale, images_[i].GetLayout().size.y * images_[i].GetLayout().scale};
				} else if (i == 3) {
					size = {160.0f, 160.0f};
				}

				const ImVec2 imagePosition = ImGui::GetCursorScreenPos();
				ImGui::GetWindowDrawList()->AddRectFilled(imagePosition, ImVec2(imagePosition.x + size.x, imagePosition.y + size.y), IM_COL32(0, 0, 0, 255));
				ImGui::Image((ImTextureID)comparisonTextures_[i].handle.ptr, size, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
			}

			ImGui::TreePop();
		}

		const std::array<const char*, 4> names = {"Player Panel", "Boss Panel", "Boss Name", "Controls"};
		for (size_t i = 0; i < images_.size(); ++i) {
			if (ImGui::TreeNode(names[i])) {
				Layout& layout = images_[i].GetLayout();
				ImGui::DragFloat2("Center Position", &layout.position.x, 1.0f);
				ImGui::DragFloat2("Size", &layout.size.x, 1.0f, 1.0f, 4000.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
				ImGui::DragFloat("Center Scale", &layout.scale, 0.01f, 0.01f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
				ImGui::TreePop();
			}

		}

		const std::array<const char*, 3> gaugeNames = {"Player HP", "Boss HP", "Charge"};
		for (size_t i = 0; i < gauges_.size(); ++i) {
			if (ImGui::TreeNode(gaugeNames[i])) {
				GaugeUI::Settings& gauge = gauges_[i].GetSettings();
				Layout& layout = gauges_[i].GetLayout();
				ImGui::DragFloat2("Offset from Panel Center", &layout.position.x, 0.5f);
				ImGui::DragFloat2("Size", &layout.size.x, 0.5f, 1.0f, 4000.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
				ImGui::DragFloat("Center Scale", &layout.scale, 0.01f, 0.01f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
				ImGui::ColorEdit3("Current", &gauge.color.x);
				ImGui::ColorEdit3("Damage Trail", &gauge.damageColor.x);
				ImGui::ColorEdit3("Background", &gauge.backgroundColor.x);
				ImGui::DragFloat("Damage Wait Time", &gauge.damageWaitTime, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
				ImGui::DragFloat("Damage Speed (ratio/sec)", &gauge.damageSpeed, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
				ImGui::TreePop();
			}

		}

		// 編集した全項目を既存の保存窓にも反映する。
		GlobalVariables(VariableMode::kWrite);
		if (ImGui::Button("Save Game UI")) {
			variables->SaveFile("Game UI");
		}

	}

	ImGui::End();
#endif
}

///==========================
// 調整値の登録・適用・保存
///==========================

void GameUI::GlobalVariables(VariableMode mode) {
	auto variables = GetGlobalVariables();
	variables->CreateGroup("Game UI");
	auto item = [&](const std::string& key, auto& value) {
		if (mode == VariableMode::kRegister) {
			variables->AddItem("Game UI", key, value);
		} else if (mode == VariableMode::kWrite) {
			variables->SetValue("Game UI", key, value);
		} else {
			variables->ApplyValue("Game UI", key, value);
		}

	};

	auto layout = [&](const std::string& name, Layout& data) {
		item(name + "Position", data.position);
		item(name + "Size", data.size);
		item(name + "Scale", data.scale);
		data.size.x = (std::max)(1.0f, data.size.x);
		data.size.y = (std::max)(1.0f, data.size.y);
		data.scale = (std::max)(0.01f, data.scale);
	};

	const std::array<std::string, 4> names = {"playerPanel", "bossPanel", "bossName", "controls"};
	for (size_t i = 0; i < images_.size(); ++i) {
		layout(names[i], images_[i].GetLayout());
	}

	const std::array<std::string, 3> gaugeNames = {"playerHp", "bossHp", "charge"};
	for (size_t i = 0; i < gauges_.size(); ++i) {
		GaugeUI::Settings& gauge = gauges_[i].GetSettings();
		const std::string& name = gaugeNames[i];
		layout(name, gauges_[i].GetLayout());
		item(name + "Color", gauge.color);
		item(name + "DamageColor", gauge.damageColor);
		item(name + "BackgroundColor", gauge.backgroundColor);
		item(name + "DamageWaitTime", gauge.damageWaitTime);
		item(name + "DamageSpeed", gauge.damageSpeed);
		gauge.damageWaitTime = (std::max)(0.0f, gauge.damageWaitTime);
		gauge.damageSpeed = (std::max)(0.01f, gauge.damageSpeed);
	}
}
