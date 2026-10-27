#include "GameResult.h"
#include <NemoEngine/NemoEngine.h>
#include <NemoEngine/Core/Utility/Easing/Easing.h>
#include <algorithm>
#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

void GameResult::Initialize() {
    overlay_.SetTexture(GetWhiteTexture1x1());
    overlay_.material_.color = {0.0f, 0.0f, 0.0f, 1.0f};
    gameOver_.Initialize("resources/Textures/UI/GameOver.png");
    retryPrompt_.Initialize("resources/Textures/UI/PushToRetry.png");
    const Vector2 resolution = GetResolution();
    gameOver_.GetLayout() = {{resolution.x * 0.5f, resolution.y * 0.4f, 0.0f}, {336.0f, 51.0f, 0.0f}, 2.0f};
    retryPrompt_.GetLayout() = {{resolution.x * 0.5f, resolution.y * 0.65f, 0.0f}, {449.0f, 51.0f, 0.0f}, 1.0f};
    congratulations_.Initialize("resources/Textures/UI/Congratulations.png");
    clear_.Initialize("resources/Textures/UI/Clear.png");
    restartPrompt_.Initialize("resources/Textures/UI/PushToRestart.png");
    congratulations_.GetLayout() = {{resolution.x * 0.74f, resolution.y * 0.4f, 0.0f}, {609.0f, 57.0f, 0.0f}, 0.85f};
    clear_.GetLayout() = {{resolution.x * 0.74f, resolution.y * 0.52f, 0.0f}, {626.0f, 96.0f, 0.0f}, 0.8f};
    restartPrompt_.GetLayout() = {{resolution.x * 0.74f, resolution.y * 0.68f, 0.0f}, {378.0f, 36.0f, 0.0f}, 1.0f};
    for (UI* shadow : {&gameOverShadow_, &clearShadow_}) {
        shadow->Initialize(GetWhiteTexture1x1());
        shadow->GetSprite().material_.color = {0.0f, 0.0f, 0.0f, 1.0f};
    }

    gameOverShadow_.GetLayout() = {{resolution.x * 0.5f, resolution.y * 0.5f, 0.0f}, {resolution.x, resolution.y, 0.0f}, 1.0f};
    clearShadow_.GetLayout() = {{resolution.x * 0.74f, resolution.y * 0.5f, 0.0f}, {resolution.x * 0.48f, resolution.y * 0.75f, 0.0f}, 1.0f};
    GlobalVariables(VariableMode::kRegister);
    GlobalVariables(VariableMode::kApply);
}

void GameResult::Start(State state) {
    if (IsActive() || (state != State::kGameOver && state != State::kClear)) {
        return;
    }

    state_ = state;
    isClear_ = state == State::kClear;
    timer_ = 0.0f;

}

bool GameResult::Update() {
    fadeInTimer_ = (std::max)(0.0f, fadeInTimer_ - GetDeltaTime());
    if (!IsActive()) {
        return false;
    }

    timer_ += GetDeltaTime();
    if (state_ == State::kRetry) {
        return timer_ >= 0.65f;
    }

    if (timer_ >= 2.3f && (IsKeyTrigger(DIK_SPACE) || IsPadTrigger(PadButton::A))) {
        state_ = State::kRetry;
        timer_ = 0.0f;
    }

    return false;
}

void GameResult::Draw() {
    GlobalVariables(VariableMode::kApply);
    DebugImGui();
    const Vector2 resolution = GetResolution();
    Transform2D transform;
    transform.position = {resolution.x * 0.5f, resolution.y * 0.5f};
    transform.scale = resolution;
    if (IsActive() && isClear_) {
        float alpha = std::clamp(timer_ / 0.6f, 0.0f, 1.0f);
        if (state_ == State::kRetry) {
            alpha = 1.0f;
        }

        clearShadow_.GetSprite().material_.color.w = alpha * clearShadowOpacity_;
        clearShadow_.Draw();
        congratulations_.GetSprite().material_.color.w = alpha;
        congratulations_.Draw();
        clear_.GetSprite().material_.color.w = alpha;
        clear_.Draw();
        restartPrompt_.GetSprite().material_.color.w = std::clamp((timer_ - 1.0f) / 0.5f, 0.0f, 1.0f);
        if (state_ == State::kRetry) {
            restartPrompt_.GetSprite().material_.color.w = 1.0f;
        }

        restartPrompt_.Draw();
    } else if (IsActive()) {
        const float displayTimer = state_ == State::kRetry ? 3.0f : timer_;
        const float darken = Ease::InOutSine(std::clamp(displayTimer / 0.8f, 0.0f, 1.0f));
        gameOverShadow_.GetSprite().material_.color.w = darken * gameOverShadowOpacity_;
        gameOverShadow_.Draw();

        const float letterAlpha = Ease::InOutSine(std::clamp((displayTimer - 0.3f) / 0.6f, 0.0f, 1.0f));
        gameOver_.GetSprite().material_.color.w = letterAlpha;
        gameOver_.Draw();
        retryPrompt_.GetSprite().material_.color.w = Ease::InOutSine(std::clamp((displayTimer - 2.3f) / 0.7f, 0.0f, 1.0f));
        retryPrompt_.Draw();
    }

    const float fadeAlpha = state_ == State::kRetry ? std::clamp(timer_ / 0.65f, 0.0f, 1.0f) : fadeInTimer_ / 0.8f;
    if (fadeAlpha > 0.0f) {
        overlay_.material_.color.w = fadeAlpha;
        DrawSprite(overlay_, transform);
    }
}

void GameResult::DebugImGui() {
#ifdef USE_IMGUI
    const std::array<const char*, 2> groups = {"Game Over UI", "Game Clear UI"};
    const std::array<UI*, 7> images = {&gameOver_, &retryPrompt_, &gameOverShadow_, &congratulations_, &clear_, &restartPrompt_, &clearShadow_};
    const std::array<const char*, 7> names = {"GameOver", "PushToRetry", "Shadow", "Congratulations", "Clear", "PushToRestart", "Shadow"};
    const std::array<size_t, 3> groupStarts = {0, 3, 7};
    const std::array<float*, 2> opacities = {&gameOverShadowOpacity_, &clearShadowOpacity_};
    for (size_t groupIndex = 0; groupIndex < groups.size(); ++groupIndex) {
        if (ImGui::Begin(groups[groupIndex])) {
            for (size_t i = groupStarts[groupIndex]; i < groupStarts[groupIndex + 1]; ++i) {
                if (ImGui::TreeNode(names[i])) {
                    UI::Layout& layout = images[i]->GetLayout();
                    ImGui::DragFloat2("Center Position", &layout.position.x, 1.0f);
                    ImGui::DragFloat2("Size", &layout.size.x, 1.0f, 1.0f, 4000.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
                    ImGui::DragFloat("Scale", &layout.scale, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
                    ImGui::TreePop();
                }

            }

            ImGui::SliderFloat("Shadow Opacity", opacities[groupIndex], 0.0f, 1.0f);
            if (groupIndex == 1) {
                ImGui::DragFloat3("Camera Offset from Player", &clearCameraOffset_.x, 0.05f);
                ImGui::TextUnformatted("X: framing / Y: height / Z: camera distance (negative)");
            }

            GlobalVariables(VariableMode::kWrite);
            if (ImGui::Button("Save")) {
                GetGlobalVariables()->SaveFile(groups[groupIndex]);
            }

        }

        ImGui::End();
    }

#endif
}

void GameResult::GlobalVariables(VariableMode mode) {
    auto* variables = GetGlobalVariables();
    variables->CreateGroup("Game Over UI");
    variables->CreateGroup("Game Clear UI");
    auto item = [&](const std::string& group, const std::string& key, auto& value) {
        if (mode == VariableMode::kRegister) {
            variables->AddItem(group, key, value);
        } else if (mode == VariableMode::kWrite) {
            variables->SetValue(group, key, value);
        } else {
            variables->ApplyValue(group, key, value);
        }

    };

    const std::array<UI*, 7> images = {&gameOver_, &retryPrompt_, &gameOverShadow_, &congratulations_, &clear_, &restartPrompt_, &clearShadow_};
    const std::array<std::string, 7> names = {"gameOver", "pushToRetry", "shadow", "congratulations", "clear", "pushToRestart", "shadow"};
    for (size_t i = 0; i < images.size(); ++i) {
        std::string group = "Game Over UI";
        if (i >= 3) {
            group = "Game Clear UI";
        }

        UI::Layout& layout = images[i]->GetLayout();
        item(group, names[i] + "Position", layout.position);
        item(group, names[i] + "Size", layout.size);
        item(group, names[i] + "Scale", layout.scale);
        layout.size.x = (std::max)(1.0f, layout.size.x);
        layout.size.y = (std::max)(1.0f, layout.size.y);
        layout.scale = (std::max)(0.01f, layout.scale);
    }

    item("Game Over UI", "shadowOpacity", gameOverShadowOpacity_);
    item("Game Clear UI", "shadowOpacity", clearShadowOpacity_);
    item("Game Clear UI", "cameraOffset", clearCameraOffset_);
    clearCameraOffset_.z = (std::min)(clearCameraOffset_.z, -0.1f);
    gameOverShadowOpacity_ = std::clamp(gameOverShadowOpacity_, 0.0f, 1.0f);
    clearShadowOpacity_ = std::clamp(clearShadowOpacity_, 0.0f, 1.0f);
}
