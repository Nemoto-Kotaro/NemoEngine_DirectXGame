#include "BossBoxLayout.h"
#include <numbers>
#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

void BossBoxLayout::Initialize(const std::string& groupName, const Model& model) {
    groupName_ = groupName;
    auto* variables = GetGlobalVariables();
    variables->CreateGroup(groupName_);
    for (size_t i = 0; i < transforms_.size(); ++i) {
        const std::string key = "Box" + std::to_string(i);
        variables->AddItem(groupName_, key + ".translate", transforms_[i].translate);
        variables->AddItem(groupName_, key + ".rotation", QuaternionMath::ToEuler(transforms_[i].rotation) / std::numbers::pi_v<float>);
        variables->AddItem(groupName_, key + ".scale", transforms_[i].scale);
    }

    ApplyGlobalVariables();
#ifdef NEMO_DEV_TOOLS
    previewModel_ = model;
    for (size_t i = 0; i < previewModel_.GetSubMeshCount(); ++i) {
        auto& material = previewModel_.GetMaterial(i);
        material.SetSurface(SurfaceUV::HalfLambert);
        material.color = {0.3f, 1.0f, 1.0f, 0.12f};
        material.enableLighting = false;
    }

#endif
}

void BossBoxLayout::Start(const std::array<Box, kBossBoxCount>& boxes) {
    for (size_t i = 0; i < boxes.size(); ++i) {
        startTransforms_[i] = boxes[i].GetBaseTransform();
    }
}

void BossBoxLayout::Update(std::array<Box, kBossBoxCount>& boxes, float motionTime, float motionTimer, EaseSelect easing, float intervalTime) {
    for (size_t i = 0; i < boxes.size(); ++i) {
        const float boxTimer = motionTimer - intervalTime * static_cast<float>(i);
        float progress = 0.0f;
        if (boxTimer >= 0.0f) {
            progress = BossMotion::GetProgress(motionTime, boxTimer, easing);
        }

        Transform& current = boxes[i].GetBaseTransform();
        current.translate = Vector3Math::Lerp(startTransforms_[i].translate, transforms_[i].translate, progress);
        current.rotation = QuaternionMath::Slerp(startTransforms_[i].rotation, transforms_[i].rotation, progress);
        current.scale = Vector3Math::Lerp(startTransforms_[i].scale, transforms_[i].scale, progress);
    }
}

void BossBoxLayout::ApplyGlobalVariables() {
    auto* variables = GetGlobalVariables();
    for (size_t i = 0; i < transforms_.size(); ++i) {
        const std::string key = "Box" + std::to_string(i);
        variables->ApplyValue(groupName_, key + ".translate", transforms_[i].translate);
        Vector3 rotation = QuaternionMath::ToEuler(transforms_[i].rotation) / std::numbers::pi_v<float>;
        if (variables->ApplyValue(groupName_, key + ".rotation", rotation)) {
            transforms_[i].rotation = QuaternionMath::FromEuler(rotation * std::numbers::pi_v<float>);
        }

        variables->ApplyValue(groupName_, key + ".scale", transforms_[i].scale);
    }
}

void BossBoxLayout::StoreGlobalVariables() {
    auto* variables = GetGlobalVariables();
    for (size_t i = 0; i < transforms_.size(); ++i) {
        const std::string key = "Box" + std::to_string(i);
        variables->SetValue(groupName_, key + ".translate", transforms_[i].translate);
        variables->SetValue(groupName_, key + ".rotation", QuaternionMath::ToEuler(transforms_[i].rotation) / std::numbers::pi_v<float>);
        variables->SetValue(groupName_, key + ".scale", transforms_[i].scale);
    }
}

void BossBoxLayout::DebugImGui() {
#if defined(USE_IMGUI) && defined(NEMO_DEV_TOOLS)
    ImGui::PushID(groupName_.c_str());
    ImGui::Checkbox("Show destinations", &isPreviewVisible_);
    ImGui::SliderInt("Box", &selectedBoxIndex_, 0, static_cast<int>(transforms_.size()) - 1);

    Transform& target = transforms_[static_cast<size_t>(selectedBoxIndex_)];
    Vector3 rotation = QuaternionMath::ToEuler(target.rotation) / std::numbers::pi_v<float>;
    bool changed = ImGui::DragFloat3("Position", &target.translate.x, 0.05f);
    if (ImGui::DragFloat3("Rotation (x PI)", &rotation.x, 0.01f)) {
        target.rotation = QuaternionMath::FromEuler(rotation * std::numbers::pi_v<float>);
        changed = true;
    }

    if (ImGui::DragFloat3("Scale", &target.scale.x, 0.01f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
        changed = true;
    }

    if (changed) {
        StoreGlobalVariables();
    }

    if (ImGui::Button("Save layout")) {
        GetGlobalVariables()->SaveFile(groupName_);
    }

    ImGui::PopID();
#endif
}

void BossBoxLayout::DrawDebug(const Transform& boss) {
#ifdef NEMO_DEV_TOOLS
    if (!isPreviewVisible_) {
        return;
    }

    for (size_t i = 0; i < transforms_.size(); ++i) {
        for (size_t mesh = 0; mesh < previewModel_.GetSubMeshCount(); ++mesh) {
            auto& color = previewModel_.GetMaterial(mesh).color;
            color.w = 0.08f;
            if (i == static_cast<size_t>(selectedBoxIndex_)) {
                color.w = 0.3f;
            }
        }

        DrawModel(previewModel_, boss * transforms_[i]);
    }

#endif
}
