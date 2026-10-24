#include "Boss.h"
#ifdef USE_IMGUI
#include <imgui.h>
#endif
#include <cstdio>

using namespace NemoEngine;

bool Boss::LoadData() {
    BossSettings settings;
    std::map<std::string, BossMotion> motions;
    const auto directory = BossMotionIO::Directory();
    if (!BossMotionIO::LoadSettings(directory / "settings.json", settings)) return false;
    std::error_code error;
    std::filesystem::directory_iterator files(directory / "motions", error);
    if (error) { Logger::Log("Boss: motion directory not found\n"); return false; }
    for (const auto& file : files) {
        if (file.path().extension() != ".json") continue;
        const auto name = file.path().stem().string();
        BossMotion motion;
        if (!BossMotionIO::IsValidName(name) || !BossMotionIO::LoadMotion(file.path(), motion)) return false;
        motions.emplace(name, motion);
    }
    if (!motions.contains(settings.initialMotion)) { Logger::Log("Boss: initial motion not found\n"); return false; }
    for (const auto& action : settings.actions) for (const auto& name : action.motions) {
        if (!motions.contains(name)) { Logger::Log("Boss: motion not found: " + name + "\n"); return false; }
    }
    settings_ = settings;
    motions_ = std::move(motions);
    return true;
}

void Boss::Initialize() {
    SetModel(CreatePrimitiveModel(PrimitiveType::Cube));
    GetModel().GetMaterial(0).color = {1.0f, 0.2f, 0.2f, 1.0f};
    isInitialized_ = LoadData();
    if (!isInitialized_) return;
    for (auto& box : boxes_) box.Initialize({});
    ResetPose();
}

void Boss::ResetPose() {
    const auto& initial = motions_.at(settings_.initialMotion);
    baseTransform_ = BossMotionPlayer::ToTransform(initial.boss.target);
    for (size_t i = 0; i < boxes_.size(); ++i) {
        boxes_[i].GetBaseTransform() = BossMotionPlayer::ToTransform(initial.boxes[i].target);
        boxes_[i].SetParented(initial.boxes[i].isParented);
    }
    nextActionIndex_ = 0;
    EnterRoot();
    ApplyVisualTransforms();
}

BossBasePose Boss::CapturePose() const {
    BossBasePose pose;
    pose.boss = baseTransform_;
    for (size_t i = 0; i < boxes_.size(); ++i) {
        pose.boxes[i] = boxes_[i].GetBaseTransform();
        pose.isParented[i] = boxes_[i].IsParented();
    }
    return pose;
}

void Boss::ApplyPose(const BossBasePose& pose) {
    baseTransform_ = pose.boss;
    for (size_t i = 0; i < boxes_.size(); ++i) {
        boxes_[i].GetBaseTransform() = pose.boxes[i];
        boxes_[i].SetParented(pose.isParented[i]);
    }
}

bool Boss::StartMotion(const std::string& name) {
    const auto found = motions_.find(name);
    if (found == motions_.end()) { Logger::Log("Boss: motion not found: " + name + "\n"); return false; }
    motionPlayer_.Start(found->second, CapturePose());
    ApplyPose(motionPlayer_.Sample(0.0f));
    hasMotion_ = true;
    isPaused_ = false;
    return true;
}

bool Boss::PlayAction(size_t index) {
    if (!isInitialized_ || index >= settings_.actions.size()) return false;
    if (!StartMotion(settings_.actions[index].motions[0])) { EnterRoot(); return false; }
    actionIndex_ = index;
    phaseIndex_ = 0;
    state_ = State::Action;
    return true;
}

void Boss::EnterRoot() {
    state_ = State::Root;
    rootTimer_ = 0.0f;
    hasMotion_ = false;
    isPaused_ = false;
}

void Boss::OnUpdate() {
    DebugImGui();
    if (!isInitialized_) return;
    const float deltaTime = GetDeltaTime();
    if (!isPaused_) {
        if (state_ == State::Root) {
            rootTimer_ += deltaTime;
            if (settings_.isAutoPlay && !settings_.actions.empty() && rootTimer_ >= settings_.rootWaitTime) PlayAction(nextActionIndex_);
        } else {
            ApplyPose(motionPlayer_.Update(deltaTime));
            if (motionPlayer_.IsFinished()) {
                if (state_ == State::Preview) isPaused_ = true;
                else if (++phaseIndex_ < 3) {
                    if (!StartMotion(settings_.actions[actionIndex_].motions[phaseIndex_])) EnterRoot();
                } else {
                    nextActionIndex_ = (actionIndex_ + 1) % settings_.actions.size();
                    EnterRoot();
                }
            }
        }
    }
    ApplyVisualTransforms();
    for (auto& box : boxes_) box.Update();
}

void Boss::ApplyVisualTransforms() {
    GetTransform() = baseTransform_;
    if (hasMotion_) GetTransform().translate += motionPlayer_.PositionOffset(motionPlayer_.GetMotion().boss);
    for (size_t i = 0; i < boxes_.size(); ++i) boxes_[i].ApplyVisualTransform(GetTransform(), hasMotion_ ? motionPlayer_.PositionOffset(motionPlayer_.GetMotion().boxes[i]) : Vector3{});
}

void Boss::OnDraw() {
    if (!isInitialized_) return;
#ifdef USE_IMGUI
    if (isCenterVisible_) {
        Transform marker = GetTransform();
        marker.scale = {0.15f, 0.15f, 0.15f};
        DrawModel(GetModel(), marker);
    }
#endif
    for (size_t i = 0; i < boxes_.size(); ++i) {
#ifdef USE_IMGUI
        auto& color = boxes_[i].GetModel().GetMaterial(0).color;
        const auto originalColor = color;
        if (isSelectedBoxHighlighted_ && selectedBox_ == static_cast<int>(i)) color = {1.0f, 0.35f, 0.05f, originalColor.w};
#endif
        boxes_[i].Draw();
#ifdef USE_IMGUI
        color = originalColor;
#endif
    }
}

#ifdef USE_IMGUI
namespace {
    bool EditText(const char* label, std::string& value) {
        char text[256];
        std::snprintf(text, sizeof(text), "%s", value.c_str());
        if (!ImGui::InputText(label, text, sizeof(text))) return false;
        value = text;
        return true;
    }

    bool EditEffect(const char* label, BossPositionEffect& effect) {
        bool isChanged = false;
        if (ImGui::TreeNode(label)) {
            isChanged |= ImGui::Checkbox("Enabled", &effect.isEnabled);
            isChanged |= ImGui::DragFloat3("Amplitude", &effect.amplitude.x, 0.01f);
            isChanged |= ImGui::DragFloat3("Frequency (Hz)", &effect.frequency.x, 0.1f);
            isChanged |= ImGui::DragFloat3("Phase (degrees)", &effect.phaseDegrees.x, 1.0f);
            ImGui::TreePop();
        }
        return isChanged;
    }

    bool EditTrack(BossMotionTrack& track) {
        bool isChanged = ImGui::Checkbox("Animate Base", &track.isEnabled);
        isChanged |= ImGui::DragFloat3("Target position", &track.target.position.x, 0.05f);
        isChanged |= ImGui::DragFloat3("Target rotation (degrees)", &track.target.rotationDegrees.x, 1.0f);
        isChanged |= ImGui::DragFloat3("Target scale", &track.target.scale.x, 0.01f, 0.001f, 100.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        isChanged |= EditEffect("Shake", track.shake);
        isChanged |= EditEffect("Wave", track.wave);
        return isChanged;
    }
}
#endif

void Boss::DebugImGui() {
#ifdef USE_IMGUI
    if (!ImGui::Begin("Boss Motion")) { ImGui::End(); return; }
    ImGui::TextWrapped("JSON: %s", BossMotionIO::Directory().string().c_str());
    if (ImGui::Button("Reload all JSON")) {
        if (LoadData()) {
            if (!isInitialized_) for (auto& box : boxes_) box.Initialize({});
            isInitialized_ = true;
            ResetPose();
            editorStatus_ = "Loaded";
        } else editorStatus_ = "Load failed; see log. Current data kept.";
    }
    if (!isInitialized_) { ImGui::TextUnformatted("Boss JSON could not be isLoaded. See log."); ImGui::End(); return; }
    ImGui::SameLine();
    if (ImGui::Button("Reset pose")) ResetPose();
    ImGui::Checkbox("Show center (debug only)", &isCenterVisible_);
    ImGui::Checkbox("Highlight selected Box", &isSelectedBoxHighlighted_);
    if (selectedBox_ >= 0) ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.05f, 1.0f), "Selected: Box %d", selectedBox_);
    ImGui::Text("State: %s / phase: %zu", state_ == State::Root ? "Root" : state_ == State::Action ? "Action" : "Preview", phaseIndex_);
    if (ImGui::Button("Stop / Root")) EnterRoot();
    ImGui::SameLine();
    ImGui::Checkbox("Pause", &isPaused_);
    auto selectMotion = [this](const char* label, std::string& name) {
        bool isChanged = false;
        if (ImGui::BeginCombo(label, name.c_str())) {
            for (const auto& entry : motions_) if (ImGui::Selectable(entry.first.c_str(), name == entry.first)) { name = entry.first; isChanged = true; }
            ImGui::EndCombo();
        }
        return isChanged;
    };
    if (ImGui::CollapsingHeader("Boss settings / action order")) {
        ImGui::Checkbox("Auto play", &settings_.isAutoPlay);
        ImGui::DragFloat("Root wait (seconds)", &settings_.rootWaitTime, 0.05f, 0.0f, 60.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        selectMotion("Initial pose JSON", settings_.initialMotion);
        for (size_t i = 0; i < settings_.actions.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            auto& action = settings_.actions[i];
            if (ImGui::TreeNode("Action", "%zu: %s", i, action.name.c_str())) {
                EditText("Name", action.name);
                selectMotion("Form JSON", action.motions[0]);
                selectMotion("Move JSON", action.motions[1]);
                selectMotion("Return JSON", action.motions[2]);
                if (ImGui::Button("Play action")) PlayAction(i);
                ImGui::SameLine();
                if (i > 0 && ImGui::Button("Move up")) {
                    EnterRoot();
                    std::swap(settings_.actions[i], settings_.actions[i - 1]);
                    nextActionIndex_ = 0;
                }
                ImGui::SameLine();
                if (i + 1 < settings_.actions.size() && ImGui::Button("Move down")) {
                    EnterRoot();
                    std::swap(settings_.actions[i], settings_.actions[i + 1]);
                    nextActionIndex_ = 0;
                }
                ImGui::SameLine();
                if (ImGui::Button("Remove action")) {
                    EnterRoot();
                    settings_.actions.erase(settings_.actions.begin() + i);
                    nextActionIndex_ = 0;
                    ImGui::TreePop();
                    ImGui::PopID();
                    break;
                }
                ImGui::TreePop();
            }
            ImGui::PopID();
        }
        if (ImGui::Button("Add action")) { EnterRoot(); settings_.actions.push_back(BossAction{}); }
        if (ImGui::Button("Save settings JSON")) editorStatus_ = BossMotionIO::SaveSettings(BossMotionIO::Directory() / "settings.json", settings_) ? "Settings saved" : "Save failed; see log";
    }
    if (!motions_.contains(selectedMotion_)) selectedMotion_ = motions_.begin()->first;
    if (selectMotion("Edit motion JSON", selectedMotion_) && state_ == State::Preview) EnterRoot();
    ImGui::InputText("New motion name", newMotionName_, sizeof(newMotionName_));
    if (ImGui::Button("Duplicate selected as new JSON")) {
        const std::string name = newMotionName_;
        if (!BossMotionIO::IsValidName(name) || motions_.contains(name)) editorStatus_ = "Use a new name: A-Z, a-z, 0-9, _ or -";
        else if (BossMotionIO::SaveMotion(BossMotionIO::Directory() / "motions" / (name + ".json"), motions_.at(selectedMotion_))) {
            motions_.emplace(name, motions_.at(selectedMotion_));
            selectedMotion_ = name;
            EnterRoot();
            editorStatus_ = "Created " + name;
        } else editorStatus_ = "Save failed; see log";
    }
    auto& edited = motions_.at(selectedMotion_);
    if (ImGui::Button("Save motion JSON")) editorStatus_ = BossMotionIO::SaveMotion(BossMotionIO::Directory() / "motions" / (selectedMotion_ + ".json"), edited) ? "Motion saved" : "Save failed; see log";
    ImGui::SameLine();
    if (ImGui::Button("Play from current Base")) {
        previewStartPose_ = CapturePose();
        StartMotion(selectedMotion_);
        state_ = State::Preview;
    }
    bool isChanged = ImGui::DragFloat("Duration (seconds)", &edited.motionTime, 0.05f, 0.001f, 120.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
    isChanged |= ImGui::Checkbox("Smooth interpolation", &edited.isSmooth);
    if (ImGui::TreeNode("Boss Base + effects")) { isChanged |= EditTrack(edited.boss); ImGui::TreePop(); }
    for (size_t i = 0; i < kBossBoxCount; ++i) {
        ImGui::PushID(static_cast<int>(i));
        ImGui::BeginGroup();
        if (ImGui::TreeNodeEx("Box", selectedBox_ == static_cast<int>(i) ? ImGuiTreeNodeFlags_Selected : ImGuiTreeNodeFlags_None, "Box %zu", i)) {
            if (ImGui::Button("Select this Box")) selectedBox_ = static_cast<int>(i);
            bool isBoxChanged = ImGui::Checkbox("Parent to Boss (local coordinates)", &edited.boxes[i].isParented);
            isBoxChanged |= EditTrack(edited.boxes[i]);
            if (isBoxChanged) selectedBox_ = static_cast<int>(i);
            isChanged |= isBoxChanged;
            ImGui::TreePop();
        }
        ImGui::EndGroup();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) selectedBox_ = static_cast<int>(i);
        ImGui::PopID();
    }
    if (state_ == State::Preview) {
        float seconds = motionPlayer_.GetMotionTimer();
        const bool isTimeChanged = ImGui::SliderFloat("Preview time", &seconds, 0.0f, edited.motionTime);
        if (isChanged || isTimeChanged) {
            motionPlayer_.Start(edited, previewStartPose_);
            ApplyPose(motionPlayer_.Update(seconds));
            if (isTimeChanged) isPaused_ = true;
        }
    }
    ImGui::TextWrapped("%s", editorStatus_.c_str());
    ImGui::TextUnformatted("Targets: absolute in chosen space. Rotation: degrees. Effects: position only.");
    ImGui::End();
#endif
}
