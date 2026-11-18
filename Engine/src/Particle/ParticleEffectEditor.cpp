#include <NemoEngine/Particle/ParticleEffect.h>

#ifdef USE_IMGUI
#include <imgui.h>
#include <imgui_stdlib.h>
#include "externals/ImGuizmo/ImCurveEdit.h"
#include <algorithm>
#include <cstdio>

namespace NemoEngine {
namespace {
	void EditParameter(const char* label, FloatParameter& parameter, bool useJapanese = false) {
		ImGui::PushID(label);
		ImGui::TextUnformatted(label);
		ImGui::SameLine();
		ImGui::Checkbox(useJapanese ? "ランダム" : "Random", &parameter.isRandom);
		if (parameter.isRandom) {
			ImGui::DragFloat(useJapanese ? "最小値" : "Min", &parameter.min, 0.01f);
			ImGui::DragFloat(useJapanese ? "最大値" : "Max", &parameter.max, 0.01f);
		} else {
			ImGui::DragFloat(useJapanese ? "固定値" : "Value", &parameter.fixed, 0.01f);
		}

		ImGui::PopID();
	}

	void EditVectorParameter(const char* label, Vector3Parameter& value, bool useJapanese = false) {
		if (!ImGui::TreeNode(label)) {
			return;
		}

		EditParameter("X", value.x, useJapanese);
		EditParameter("Y", value.y, useJapanese);
		EditParameter("Z", value.z, useJapanese);
		ImGui::TreePop();
	}

	struct CurveWidget : ImCurveEdit::Delegate {
		std::vector<ImVec2> points;
		ImVec2 minimum{ 0, 0 };
		ImVec2 maximum{ 1, 1 };
		float limit = 1.0f;

		size_t GetCurveCount() override { return 1; }
		ImVec2& GetMin() override { return minimum; }
		ImVec2& GetMax() override { return maximum; }
		size_t GetPointCount(size_t) override { return points.size(); }
		uint32_t GetCurveColor(size_t) override { return IM_COL32(100, 210, 255, 255); }
		ImVec2* GetPoints(size_t) override { return points.data(); }
		int EditPoint(size_t, int index, ImVec2 value) override {
			const float lower = index == 0 ? 0.0f : points[index - 1].x + 0.0001f;
			const float upper = index + 1 == static_cast<int>(points.size()) ? 1.0f : points[index + 1].x - 0.0001f;
			if (lower <= upper) {
				points[index].x = std::clamp(value.x, lower, upper);
			}

			points[index].y = std::clamp(value.y, 0.0f, limit);
			return index;
		}

		void AddPoint(size_t, ImVec2 value) override {
			if (points.size() >= 64) {
				return;
			}

			value.x = std::clamp(value.x, 0.0f, 1.0f);
			value.y = std::clamp(value.y, 0.0f, limit);
			for (std::vector<ImVec2>::iterator point = points.begin(); point != points.end(); ++point) {
				if (point->x == value.x) {
					return;
				}

				if (point->x > value.x) {
					points.insert(point, value);
					return;
				}
			}

			points.push_back(value);
		}
	};
}

void ParticleEffectEditor::RefreshPresetFiles() {
	presetFiles_.clear();
	std::error_code error;
	const std::filesystem::recursive_directory_iterator end;
	for (std::filesystem::recursive_directory_iterator file("Resources/ParticleEffects",
		std::filesystem::directory_options::skip_permission_denied, error);
		!error && file != end; file.increment(error)) {
		std::error_code fileError;
		if (file->path().extension() == ".json" && file->is_regular_file(fileError)) {
			presetFiles_.push_back(file->path());
		}
	}

	std::sort(presetFiles_.begin(), presetFiles_.end());
}

void ParticleEffectEditor::Open(bool shouldFocus) {
	RefreshPresetFiles();
	isOpen_ = true;
	if (shouldFocus) {
		ImGui::SetNextWindowFocus();
	}
}

void ParticleEffectEditor::Update(float deltaTime) {
	if (!isOpen_) {
		return;
	}

	preview_.Update(deltaTime);
	const auto clearSelection = [&]() {
		hasPreset_ = false;
		path_.clear();
		savedPath_.clear();
		message_.clear();
		preview_.Stop();
	};
	const bool hasUnsavedChanges = hasPreset_ &&
		(savedPath_.empty() || path_ != savedPath_ || !(preset_ == savedPreset_));
	const auto save = [&]() {
		if (!preset_.Save(path_)) {
			message_ = "保存できませんでした。設定値とファイルパスを確認してください。";
			return false;
		}

		savedPreset_ = preset_;
		savedPath_ = path_;
		RefreshPresetFiles();
		message_ = "Saved";
		return true;
	};
	const auto load = [&](const std::string& path) {
		if (!preset_.Load(path)) {
			message_ = "読み込めませんでした。ファイルの場所と内容を確認してください。";
			return;
		}

		path_ = path;
		hasPreset_ = true;
		savedPreset_ = preset_;
		savedPath_ = path_;
		emitterIndex_ = 0;
		preview_.Stop();
		message_ = "Loaded";
	};
	const auto requestLoad = [&](const std::string& path) {
		if (path.empty()) {
			message_ = "File Path を指定してください。";
			return;
		}

		if (hasUnsavedChanges) {
			pendingLoadPath_ = path;
			ImGui::OpenPopup("未保存の変更###Unsaved changes");
		} else {
			load(path);
		}
	};
	bool isWindowOpen = true;
	const bool isWindowVisible = ImGui::Begin("Particle Editor###Particle Effect Editor", &isWindowOpen);
	if (!isWindowOpen) {
		if (!hasUnsavedChanges) {
			isOpen_ = false;
		} else {
			ImGui::OpenPopup("未保存の変更###Unsaved changes");
		}
	}

	if (isWindowVisible && isWindowOpen) {
		const std::filesystem::path selected = std::filesystem::path(savedPath_).lexically_normal();
		const std::string filename = selected.filename().string();
		const char* presetLabel = "未選択";
		if (hasPreset_) {
			presetLabel = filename.empty() ? "未保存のプリセット" : filename.c_str();
		}

		std::string selection;
		bool shouldDeselect = false;
		if (ImGui::BeginCombo("Preset", presetLabel)) {
			shouldDeselect = ImGui::Selectable("未選択", !hasPreset_) && hasPreset_;
			if (presetFiles_.empty()) {
				ImGui::TextUnformatted("No presets");
			}

			for (const std::filesystem::path& file : presetFiles_) {
				const std::string path = file.generic_string();
				const std::string name = file.lexically_relative("Resources/ParticleEffects").generic_string();
				if (ImGui::Selectable(name.c_str(), file.lexically_normal() == selected)) {
					selection = path;
				}
			}

			ImGui::EndCombo();
		}

		ImGui::SameLine();
		if (ImGui::Button("Refresh")) {
			RefreshPresetFiles();
		}

		if (shouldDeselect) {
			if (hasUnsavedChanges) {
				isDeselectPending_ = true;
				ImGui::OpenPopup("未保存の変更###Unsaved changes");
			} else {
				clearSelection();
			}
		} else if (!selection.empty()) {
			requestLoad(selection);
		}

		ImGui::InputText("File Path", &path_);
		if (!hasPreset_) {
			if (ImGui::Button("Load")) {
				requestLoad(path_);
			}

			ImGui::SameLine();
			if (ImGui::Button("New")) {
				preset_ = ParticleEffectPreset{};
				hasPreset_ = true;
				emitterIndex_ = 0;
				fieldIndex_ = 0;
				message_.clear();
				if (path_.empty()) {
					path_ = "Resources/ParticleEffects/Effect.json";
				}
			}

			if (!hasPreset_) {
				ImGui::TextDisabled("プリセットを選ぶか、New で作成してください。");
				ImGui::TextUnformatted(message_.c_str());
			}

			ImGui::End();
			return;
		}

		if (ImGui::Button("Save")) {
			save();
		}

		ImGui::SameLine();
		if (ImGui::Button("Load")) {
			requestLoad(path_);
		}

		if (ImGui::Button("Play / Restart")) {
			message_ = preview_.Play(preset_, {}) ? "Playing" : "再生できませんでした。設定値と素材のパスを確認してください。";
		}

		ImGui::SameLine();
		if (ImGui::Button("Solo")) {
			message_ = preview_.Play(preset_, {}, emitterIndex_) ? "選択中のエミッターを再生中" : "選択中のエミッターを再生できませんでした。設定値と素材のパスを確認してください。";
		}

		ImGui::SameLine();
		if (ImGui::Button("Stop")) {
			preview_.Stop();
		}

		ImGui::Checkbox("範囲を表示", &isBoundsVisible_);
		ImGui::Text("粒子数：%zu", preview_.GetParticleCount());
		ImGui::TextUnformatted(message_.c_str());

		std::vector<ParticleEmitterPreset>& emitters = preset_.emitters;
		if (ImGui::BeginCombo("Emitter", emitters[emitterIndex_].name.c_str())) {
			for (int i = 0; i < static_cast<int>(emitters.size()); ++i) {
				ImGui::PushID(i);
				if (ImGui::Selectable(emitters[i].name.c_str(), emitterIndex_ == i)) {
					emitterIndex_ = i;
				}

				ImGui::PopID();
			}

			ImGui::EndCombo();
		}

		ImGui::BeginDisabled(emitters.size() >= 32);
		if (ImGui::Button("エミッターを追加")) {
			emitters.emplace_back();
			emitterIndex_ = static_cast<int>(emitters.size()) - 1;
		}

		ImGui::SameLine();
		if (ImGui::Button("Duplicate")) {
			ParticleEmitterPreset copy = emitters[emitterIndex_];
			copy.name += " Copy";
			emitters.push_back(std::move(copy));
			emitterIndex_ = static_cast<int>(emitters.size()) - 1;
		}

		ImGui::EndDisabled();
		ImGui::SameLine();
		ImGui::BeginDisabled(emitters.size() <= 1);
		if (ImGui::Button("エミッターを削除")) {
			emitters.erase(emitters.begin() + emitterIndex_);
			emitterIndex_ = (std::min)(emitterIndex_, static_cast<int>(emitters.size()) - 1);
		}

		ImGui::EndDisabled();

		ImGui::Checkbox("エフェクト全体をカメラに向ける", &preset_.isBillboard);
		ImGui::TextDisabled("再生し直すとプレビューに反映");
		if (ImGui::CollapsingHeader("発生タイミング", ImGuiTreeNodeFlags_DefaultOpen)) {
			float endTime = 0.1f;
			for (const ParticleEmitterPreset& track : emitters) {
				const float duration = track.isRepeating ? (std::max)(track.duration, 1.0f) : 0.0f;
				endTime = (std::max)(endTime, track.delay + duration);
			}

			ImGui::TextUnformatted("発生タイムライン");
			ImGui::TextDisabled("点：単発  帯：繰り返し  ｜  右側の行を左右にドラッグして開始時刻を調整");
			const float nameWidth = (std::min)(140.0f, ImGui::GetContentRegionAvail().x * 0.35f);
			const ImVec2 ruler = ImGui::GetCursorScreenPos();
			const float rulerWidth = (std::max)(1.0f, ImGui::GetContentRegionAvail().x - nameWidth);
			ImDrawList* timeline = ImGui::GetWindowDrawList();
			for (int tick = 0; tick <= 4; ++tick) {
				const float fraction = tick / 4.0f;
				char label[32];
				snprintf(label, sizeof(label), "%.2fs", endTime * fraction);
				float x = ruler.x + nameWidth + fraction * rulerWidth;
				if (tick == 4) {
					x -= ImGui::CalcTextSize(label).x;
				}

				timeline->AddText({ x, ruler.y }, IM_COL32(185, 195, 205, 255), label);
			}

			ImGui::Dummy({ 0, ImGui::GetTextLineHeight() });
			for (size_t i = 0; i < emitters.size(); ++i) {
				ParticleEmitterPreset& track = emitters[i];
				ImGui::PushID(static_cast<int>(i));
				const ImVec2 position = ImGui::GetCursorScreenPos();
				const float width = (std::max)(1.0f, ImGui::GetContentRegionAvail().x);
				const float start = position.x + nameWidth + track.delay / endTime * (width - nameWidth - 1);
				float trackEnd = track.delay;
				if (track.isRepeating) {
					trackEnd = track.duration < 0.0f ? endTime : track.delay + track.duration;
				}

				const float end = position.x + nameWidth + trackEnd / endTime * (width - nameWidth - 1);
				ImDrawList* draw = ImGui::GetWindowDrawList();
				if (ImGui::InvisibleButton("Emission track", { width, 19 })) {
					emitterIndex_ = static_cast<int>(i);
				}

				if (ImGui::IsItemActivated()) {
					emitterIndex_ = static_cast<int>(i);
					timelineDragStart_ = track.delay;
					timelineDragScale_ = 0.0f;
					if (ImGui::GetIO().MousePos.x >= position.x + nameWidth && width > nameWidth + 1.0f) {
						timelineDragScale_ = endTime / (width - nameWidth - 1.0f);
					}
				}

				if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left) && timelineDragScale_ > 0.0f) {
					const float offset = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).x * timelineDragScale_;
					track.delay = std::clamp(timelineDragStart_ + offset, 0.0f, 600.0f);
				}

				draw->AddRectFilled(position, { position.x + width, position.y + 18 }, IM_COL32(55, 55, 65, 255));
				const ImU32 color = i == static_cast<size_t>(emitterIndex_) ? IM_COL32(40, 135, 205, 255) : IM_COL32(65, 95, 120, 255);
				for (int tick = 0; tick <= 4; ++tick) {
					const float x = position.x + nameWidth + (width - nameWidth - 1) * tick / 4.0f;
					draw->AddLine({ x, position.y }, { x, position.y + 18 }, IM_COL32(86, 91, 105, 255));
				}

				if (track.isRepeating) {
					draw->AddRectFilled({ start, position.y + 4 }, { (std::max)(start + 2, end), position.y + 14 }, color, 3.0f);
				} else {
					draw->AddCircleFilled({ start, position.y + 9 }, 4.0f, color);
				}

				draw->PushClipRect(position, { position.x + nameWidth - 2, position.y + 18 }, true);
				draw->AddText({ position.x + 4, position.y + 1 }, IM_COL32_WHITE, track.name.c_str());
				draw->PopClipRect();
				ImGui::PopID();
			}

			ParticleEmitterPreset& timing = emitters[emitterIndex_];
			ImGui::DragFloat("開始までの時間（秒）", &timing.delay, 0.01f, 0, 600, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragInt("1回の発生数", &timing.count, 1, 1, 4096, "%d", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragInt("最大同時粒子数", &timing.capacity, 1, 1, 4096, "%d", ImGuiSliderFlags_AlwaysClamp);
			ImGui::Checkbox("繰り返し発生", &timing.isRepeating);
			if (timing.isRepeating) {
				ImGui::DragFloat("繰り返し間隔（秒）", &timing.interval, 0.01f, 0.01f, 600, "%.2f", ImGuiSliderFlags_AlwaysClamp);
				bool isUnlimited = timing.duration < 0.0f;
				if (ImGui::Checkbox("終了せず発生し続ける", &isUnlimited)) {
					timing.duration = isUnlimited ? -1.0f : 1.0f;
				}

				if (!isUnlimited) {
					ImGui::DragFloat("繰り返し期間（秒）", &timing.duration, 0.01f, 0, 600, "%.2f", ImGuiSliderFlags_AlwaysClamp);
				}
			}
		}

		ParticleEmitterPreset& emitterPreset = emitters[emitterIndex_];
		ImGui::InputText("Name", &emitterPreset.name);
		if (ImGui::CollapsingHeader("発生形状と方向", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::DragFloat3("位置", &emitterPreset.offset.x, 0.01f);
			ImGui::DragFloat3("回転（ラジアン）", &emitterPreset.rotation.x, 0.01f);
			ParticleEmission& shape = emitterPreset.emission;
			int type = static_cast<int>(shape.shape);
			if (ImGui::Combo("形状", &type, "点\0ボックス\0球\0円盤・リング\0円すい\0")) {
				shape.shape = static_cast<ParticleShape>(type);
			}

			if (shape.shape != ParticleShape::Point) {
				ImGui::Checkbox("表面・外周のみ", &shape.isSurfaceOnly);
			}

			if (shape.shape == ParticleShape::Box) {
				ImGui::DragFloat3("中心から端までの長さ", &shape.halfSize.x, 0.01f, 0, 100000, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			}

			if (shape.shape >= ParticleShape::Sphere) {
				ImGui::DragFloat("半径", &shape.radius, 0.01f, 0, 100000, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			}

			if (shape.shape == ParticleShape::Cone) {
				ImGui::DragFloat("高さ", &shape.height, 0.01f, 0, 100000, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			}

			int direction = static_cast<int>(shape.direction);
			if (ImGui::Combo("発生方向", &direction, "初速ベクトル\0固定方向\0外向き\0指定方向の周囲に拡散\0")) {
				shape.direction = static_cast<ParticleDirection>(direction);
			}

			EditVectorParameter("発生位置のずれ（ローカル）", emitterPreset.spawn.localOffset, true);
			if (shape.direction == ParticleDirection::InitialVelocity) {
				EditVectorParameter("初速", emitterPreset.spawn.velocity, true);
			} else {
				ImGui::DragFloat3("基準方向", &shape.axis.x, 0.01f);
				if (shape.direction == ParticleDirection::Spread) {
					ImGui::SliderAngle("拡散角", &shape.spread, 0, 180);
				}

				EditParameter("速さ", shape.speed, true);
			}
		}

		if (ImGui::CollapsingHeader("寿命と動き")) {
			EditParameter("寿命（秒）", emitterPreset.spawn.lifetime);
			EditVectorParameter("初期回転（rad）", emitterPreset.spawn.rotationEuler);
			EditVectorParameter("回転速度（rad/秒）", emitterPreset.spawn.angularVelocity);
			ImGui::DragFloat3("加速度", &emitterPreset.motion.acceleration.x, 0.05f);
			ImGui::DragFloat("抵抗", &emitterPreset.motion.drag, 0.01f, 0, 1000, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::Checkbox("発生元へ収束", &emitterPreset.motion.isConverging);
			if (emitterPreset.motion.isConverging) {
				ImGui::DragFloat("収束時の周回速度（ラジアン/秒）", &emitterPreset.motion.convergeOrbitSpeed,
					0.05f, -100.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			}
		}

		if (ImGui::CollapsingHeader("見た目")) {
			ImGui::InputText("Model Path", &emitterPreset.modelPath);
			ImGui::InputText("Texture Path", &emitterPreset.texturePath);
			ImGui::TextUnformatted("空欄の場合は板とモデル既定のテクスチャを利用");
			ImGui::Checkbox("Billboard", &emitterPreset.isBillboard);
			if (emitterPreset.isBillboard) {
				ImGui::Checkbox("粒子の縦軸を発生元へ向ける", &emitterPreset.motion.isFacingCenter);
			}
			int blend = emitterPreset.isAdditive ? 1 : 0;
			if (ImGui::Combo("Blend", &blend, "Alpha\0Additive\0")) {
				emitterPreset.isAdditive = blend == 1;
			}

			EditVectorParameter("生まれたときの大きさ", emitterPreset.spawn.startScale);
			EditVectorParameter("消える直前の大きさ", emitterPreset.spawn.endScale);
			Vector4 color{ emitterPreset.spawn.startColor.x.fixed, emitterPreset.spawn.startColor.y.fixed,
				emitterPreset.spawn.startColor.z.fixed, 1.0f };
			if (ImGui::ColorEdit3("Color", &color.x, ImGuiColorEditFlags_DisplayHSV | ImGuiColorEditFlags_NoInputs)) {
				const Vector4Parameter selectedColor = Vector4Parameter::Fixed(color);
				emitterPreset.spawn.startColor.x = selectedColor.x;
				emitterPreset.spawn.startColor.y = selectedColor.y;
				emitterPreset.spawn.startColor.z = selectedColor.z;
				emitterPreset.spawn.endColor.x = selectedColor.x;
				emitterPreset.spawn.endColor.y = selectedColor.y;
				emitterPreset.spawn.endColor.z = selectedColor.z;
			}

			ImGui::TextDisabled("透明度は寿命カーブで調整");
		}

		if (ImGui::CollapsingHeader("寿命カーブ")) {
			ImGui::Combo("Curve", &curveIndex_, "サイズ倍率\0不透明度倍率\0速度倍率\0");
			std::vector<Vector2>* curves[]{ &emitterPreset.motion.size, &emitterPreset.motion.alpha, &emitterPreset.motion.speed };
			std::vector<Vector2>& keys = *curves[curveIndex_];
			CurveWidget widget;
			const bool isAlphaCurve = curveIndex_ == 1;
			widget.limit = isAlphaCurve ? 1.0f : 100.0f;
			widget.maximum.y = isAlphaCurve ? 1.0f : 2.0f;
			for (const Vector2& key : keys) {
				widget.points.emplace_back(key.x, key.y);
				widget.maximum.y = (std::max)(widget.maximum.y, key.y);
			}

			if (widget.points.empty()) {
				widget.points = { {0, 1}, {1, 1} };
			}

			ImGui::TextUnformatted("線をダブルクリックしてキーを追加し、ドラッグで移動できます。");
			ImVector<ImCurveEdit::EditPoint> selection;
			const std::vector<ImVec2> previous = widget.points;
			ImCurveEdit::Edit(widget, { ImGui::GetContentRegionAvail().x, 150 }, ImGui::GetID("Lifetime curve"), nullptr, &selection);
			bool isCurveEdited = previous.size() != widget.points.size();
			for (size_t i = 0; i < previous.size() && !isCurveEdited; ++i) {
				isCurveEdited = previous[i].x != widget.points[i].x || previous[i].y != widget.points[i].y;
			}

			if (ImGui::Button("選択したキーを削除")) {
				for (int i = selection.Size - 1; i >= 0; --i) {
					const int index = selection[i].pointIndex;
					if (index >= 0 && index < static_cast<int>(widget.points.size())) {
						widget.points.erase(widget.points.begin() + index);
						isCurveEdited = true;
					}
				}
			}

			ImGui::SameLine();
			if (ImGui::Button("カーブをリセット")) {
				widget.points.clear();
				isCurveEdited = true;
			}

			if (isCurveEdited) {
				keys.clear();
				for (const ImVec2& point : widget.points) {
					keys.emplace_back(point.x, point.y);
				}
			}
		}

		if (ImGui::CollapsingHeader("寿命に応じた色")) {
			std::vector<ParticleColorKey>& tint = emitterPreset.motion.tint;
			ImGui::TextDisabled("左が誕生、右が消滅。白は基本色のまま。");
			const ImVec2 origin = ImGui::GetCursorScreenPos();
			const float width = (std::max)(1.0f, ImGui::GetContentRegionAvail().x);
			ImDrawList* gradient = ImGui::GetWindowDrawList();
			size_t nextIndex = 0;
			constexpr int kGradientSteps = 64;
			for (int step = 0; step < kGradientSteps; ++step) {
				const float ratio = (step + 0.5f) / kGradientSteps;
				while (nextIndex < tint.size() && tint[nextIndex].time <= ratio) {
					++nextIndex;
				}

				Vector3 color{ 1, 1, 1 };
				if (!tint.empty()) {
					if (nextIndex == 0) {
						color = tint.front().color;
					} else if (nextIndex == tint.size()) {
						color = tint.back().color;
					} else {
						const ParticleColorKey& previous = tint[nextIndex - 1];
						const ParticleColorKey& next = tint[nextIndex];
						color = ColorMath::LerpHSV(previous.color, next.color, (ratio - previous.time) / (next.time - previous.time));
					}
				}

				const ImU32 fill = ImGui::GetColorU32(ImVec4(color.x, color.y, color.z, 1.0f));
				gradient->AddRectFilled({ origin.x + width * step / kGradientSteps, origin.y },
					{ origin.x + width * (step + 1) / kGradientSteps, origin.y + 18 }, fill);
			}

			ImGui::Dummy({ width, 18 });
			for (size_t i = 0; i < tint.size(); ++i) {
				ImGui::PushID(static_cast<int>(i));
				const float minTime = i == 0 ? 0.0f : tint[i - 1].time + 0.001f;
				const float maxTime = i + 1 == tint.size() ? 1.0f : tint[i + 1].time - 0.001f;
				if (minTime < maxTime) {
					ImGui::SliderFloat("寿命内の位置", &tint[i].time, minTime, maxTime);
				}

				ImGui::ColorEdit3("Color", &tint[i].color.x, ImGuiColorEditFlags_DisplayHSV | ImGuiColorEditFlags_NoInputs);
				const bool shouldRemove = ImGui::Button("色キーを削除");
				ImGui::PopID();
				if (shouldRemove) {
					tint.erase(tint.begin() + i);
					break;
				}
			}

			if (tint.size() < 64 && ImGui::Button("色キーを追加")) {
				float bestGap = 0.0f;
				float previousTime = 0.0f;
				float time = 0.5f;
				for (size_t i = 0; i <= tint.size(); ++i) {
					const float end = i == tint.size() ? 1.0f : tint[i].time;
					if (end - previousTime > bestGap) {
						bestGap = end - previousTime;
						time = (previousTime + end) * 0.5f;
					}

					previousTime = end;
				}

				std::vector<ParticleColorKey>::iterator next = tint.begin();
				while (next != tint.end() && next->time < time) {
					++next;
				}

				tint.insert(next, ParticleColorKey{ time });
			}
		}

		if (ImGui::CollapsingHeader("場")) {
			if (preset_.fields.size() < 32 && ImGui::Button("場を追加")) {
				preset_.fields.emplace_back();
				fieldIndex_ = static_cast<int>(preset_.fields.size()) - 1;
			}

			if (!preset_.fields.empty()) {
				fieldIndex_ = (std::min)(fieldIndex_, static_cast<int>(preset_.fields.size()) - 1);
				if (ImGui::BeginCombo("編集する場", ("場 " + std::to_string(fieldIndex_ + 1)).c_str())) {
					for (size_t i = 0; i < preset_.fields.size(); ++i) {
						const std::string name = "場 " + std::to_string(i + 1);
						if (ImGui::Selectable(name.c_str(), fieldIndex_ == static_cast<int>(i))) {
							fieldIndex_ = static_cast<int>(i);
						}
					}

					ImGui::EndCombo();
				}

				ParticleField& field = preset_.fields[fieldIndex_];
				ImGui::Separator();
				ImGui::DragFloat3("中心", &field.center.x, 0.01f);
				ImGui::DragFloat("Radius", &field.radius, 0.01f, 0, 100000, "%.2f", ImGuiSliderFlags_AlwaysClamp);
				ImGui::Checkbox("範囲内で消滅", &field.isKillEnabled);
				ImGui::Checkbox("風を適用", &field.isWindEnabled);
				if (field.isWindEnabled) {
					ImGui::DragFloat3("風の加速度", &field.windAcceleration.x, 0.01f);
				}

				const bool shouldRemove = ImGui::Button("場を削除");
				if (shouldRemove) {
					preset_.fields.erase(preset_.fields.begin() + fieldIndex_);
				}
			}
		}
	}

	if (ImGui::BeginPopupModal("未保存の変更###Unsaved changes", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
		const bool isLoadingPreset = !pendingLoadPath_.empty();
		const char* prompt = "閉じる前にパーティクルの設定を保存しますか？";
		if (isLoadingPreset) {
			prompt = "別のプリセットを読み込む前に設定を保存しますか？";
		} else if (isDeselectPending_) {
			prompt = "選択を解除する前に設定を保存しますか？";
		}

		ImGui::TextUnformatted(prompt);
		ImGui::TextUnformatted(path_.c_str());
		if (ImGui::Button("保存して続行")) {
			if (save()) {
				if (isLoadingPreset) {
					load(pendingLoadPath_);
				} else if (isDeselectPending_) {
					clearSelection();
				} else {
					isOpen_ = false;
				}

				pendingLoadPath_.clear();
				isDeselectPending_ = false;
				ImGui::CloseCurrentPopup();
			}
		}

		ImGui::SameLine();
		if (ImGui::Button("破棄して続行")) {
			preset_ = savedPreset_;
			path_ = savedPath_;
			emitterIndex_ = 0;
			message_.clear();
			if (isLoadingPreset) {
				if (savedPath_.empty()) {
					hasPreset_ = false;
				}

				load(pendingLoadPath_);
			} else if (isDeselectPending_ || savedPath_.empty()) {
				clearSelection();
				if (!isDeselectPending_) {
					isOpen_ = false;
				}
			} else {
				isOpen_ = false;
			}

			pendingLoadPath_.clear();
			isDeselectPending_ = false;
			ImGui::CloseCurrentPopup();
		}

		ImGui::SameLine();
		if (ImGui::Button("Cancel")) {
			pendingLoadPath_.clear();
			isDeselectPending_ = false;
			ImGui::CloseCurrentPopup();
		}

		ImGui::SetItemDefaultFocus();
		ImGui::TextUnformatted(message_.c_str());
		ImGui::EndPopup();
	}

	ImGui::End();
	if (!isOpen_) {
		preview_.Stop();
	}
}

void ParticleEffectEditor::Draw() {
	if (!isOpen_ || !hasPreset_) {
		return;
	}

	preview_.Draw();
	if (isBoundsVisible_) {
		const ParticleEmitterPreset& emitterPreset = preset_.emitters[emitterIndex_];
		ParticleEmitter bounds(0);
		bounds.GetTransform().translate = emitterPreset.offset;
		bounds.GetTransform().rotation = QuaternionMath::FromEuler(emitterPreset.rotation);
		bounds.GetSpawnSettings() = emitterPreset.spawn;
		bounds.emission = emitterPreset.emission;
		bounds.DrawDebug();
		for (const ParticleField& field : preset_.fields) {
			field.DrawDebug();
		}
	}
}
} // namespace NemoEngine
#endif
