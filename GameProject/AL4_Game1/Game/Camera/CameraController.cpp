#include "CameraController.h"
#include "CameraArea.h"
#include "../Object/Player.h"
#include <NemoEngine/Core/Utility/Easing/Easing.h>


#include <cassert>
#include <algorithm>
#include <cmath>
#include <numbers>
#ifdef USE_IMGUI
#include <imgui.h>
#endif
using namespace NemoEngine;

void CameraController::Initialize(Camera* camera, Player* target) {
    assert(camera && target);
    camera_ = camera;
    target_ = target;
    isBossTransitioning_ = false;
    referenceRotation_ = camera_->GetTransform().rotation;
    referenceFovY_ = camera_->GetFovY();
    RegisterGlobalVariables();
    ApplyGlobalVariables();
    SnapTo({(std::max)(target_->GetTransform().translate.x, followMinX_), height_, -followDistance_});
}

void CameraController::Update() {
    ApplyGlobalVariables();
    target_->ScrollPushLeft(followMinX_ - GetViewHalfSize().x);
    const float cameraX = camera_->GetTransform().translate.x;
    const float playerX = target_->GetTransform().translate.x;
    const float offsetX = playerX - cameraX;
    const float outsideX = offsetX - std::clamp(offsetX, margin_.left, margin_.right);
    const Vector3 focus{cameraX + outsideX, height_, -followDistance_};
    const float followRate = 1.0f - std::exp(-followResponse_ * GetDeltaTime());
    Vector3 position = Vector3Math::Lerp(camera_->GetTransform().translate, focus, followRate);
    position.x = std::clamp(position.x, (std::max)(movableArea_.left, followMinX_), movableArea_.right);
    SnapTo(position);
    DebugImGui();
}

void CameraController::StartBossBattle() {
    bossTransitionStartPosition_ = camera_->GetTransform().translate;
    bossTransitionTimer_ = 0.0f;
    isBossTransitioning_ = true;
}

void CameraController::UpdateBossBattle(const Vector3* focus, float lookAngle, float response, float zoom, float heightOffset) {
    ApplyGlobalVariables();
    const Vector3 targetPosition{bossTargetX_, height_ + heightOffset, -bossDistance_};
    Vector3 position;
    if (isBossTransitioning_) {
        bossTransitionTimer_ += GetDeltaTime();
        float progress = 1.0f;
        if (bossTransitionTime_ > 0.0f) {
            progress = std::clamp(bossTransitionTimer_ / bossTransitionTime_, 0.0f, 1.0f);
        }

        position = Vector3Math::Lerp(bossTransitionStartPosition_, targetPosition, Ease::OutCubic(progress));
        if (progress >= 1.0f) {
            isBossTransitioning_ = false;
        }

    } else {
        const float followRate = 1.0f - std::exp(-bossResponse_ * GetDeltaTime());
        position = Vector3Math::Lerp(camera_->GetTransform().translate, targetPosition, followRate);
    }

    Quaternion targetRotation = referenceRotation_;
    if (focus) {
        const Quaternion lookRotation = QuaternionMath::LookRotation(*focus - position, {0.0f, 1.0f, 0.0f});
        targetRotation = QuaternionMath::RotateTowards(referenceRotation_, lookRotation, lookAngle * std::numbers::pi_v<float>);
    }

    Transform transform = camera_->GetTransform();
    const float lookRate = 1.0f - std::exp(-response * GetDeltaTime());
    transform.rotation = QuaternionMath::Slerp(transform.rotation, targetRotation, lookRate);
    const float targetFovY = 2.0f * std::atan(std::tan(referenceFovY_ * 0.5f) / zoom);
    camera_->SetFovY(std::lerp(camera_->GetFovY(), targetFovY, lookRate));
    camera_->SetTransform(transform);
    SnapTo(position);
    const float angle = QuaternionMath::Angle(referenceRotation_, camera_->GetTransform().rotation);
    CameraArea area;
    if (angle <= AngleMath::DegreeToRadian(45.0f) + 0.000001f && area.Update(*camera_, target_->GetTransform().translate.z)) {
        target_->ScrollPush(area);
    }

    DebugImGui();
}

void CameraController::SnapToBossBattle() {
    ApplyGlobalVariables();
    SnapTo({bossTargetX_, height_, -bossDistance_});
}

AABB CameraController::GetBossArea() const {
    const Vector2 resolution = camera_->Get2DTargetScreenSize();
    const float halfHeight = std::tan(camera_->GetFovY() * 0.5f) * (bossDistance_ + target_->GetTransform().translate.z);
    const float halfWidth = halfHeight * resolution.x / resolution.y;
    return {{bossTargetX_ - halfWidth, height_ - halfHeight, 0.0f}, {bossTargetX_ + halfWidth, height_ + halfHeight, 0.0f}};
}

void CameraController::SnapTo(Vector3 position) {
    Transform transform = camera_->GetTransform();
    transform.translate = position;
    camera_->SetTransform(transform);
    camera_->UpdateMatrix();
}

Vector2 CameraController::GetViewHalfSize() const {
    const Vector2 resolution = GetResolution();

    const float distance = target_->GetTransform().translate.z - target_->GetHalfSize().z - camera_->GetTransform().translate.z;
    const float halfHeight = std::tan(camera_->GetFovY() * 0.5f) * distance;
    const float halfWidth = halfHeight * resolution.x / resolution.y;
    return {halfWidth, halfHeight};
}

void CameraController::RegisterGlobalVariables() {
    auto* variables = GetGlobalVariables();
    variables->CreateGroup("Camera");
    variables->AddItem("Camera", "height", height_);
    variables->AddItem("Camera", "followDistance", followDistance_);
    variables->AddItem("Camera", "followMinX", followMinX_);
    variables->AddItem("Camera", "bossDistance", bossDistance_);
    variables->AddItem("Camera", "bossTargetX", bossTargetX_);
    variables->AddItem("Camera", "followResponse", followResponse_);
    variables->AddItem("Camera", "bossResponse", bossResponse_);
    variables->AddItem("Camera", "bossTransitionTime", bossTransitionTime_);
    variables->AddItem("Camera", "marginLeft", margin_.left);
    variables->AddItem("Camera", "marginRight", margin_.right);
}

void CameraController::ApplyGlobalVariables() {
    auto* variables = GetGlobalVariables();
    variables->ApplyValue("Camera", "height", height_);
    variables->ApplyValue("Camera", "followDistance", followDistance_);
    variables->ApplyValue("Camera", "followMinX", followMinX_);
    variables->ApplyValue("Camera", "bossDistance", bossDistance_);
    variables->ApplyValue("Camera", "bossTargetX", bossTargetX_);
    variables->ApplyValue("Camera", "followResponse", followResponse_);
    variables->ApplyValue("Camera", "bossResponse", bossResponse_);
    variables->ApplyValue("Camera", "bossTransitionTime", bossTransitionTime_);
    bossTransitionTime_ = (std::max)(bossTransitionTime_, 0.0f);
    variables->ApplyValue("Camera", "marginLeft", margin_.left);
    variables->ApplyValue("Camera", "marginRight", margin_.right);
}

void CameraController::DebugImGui() {
#ifdef USE_IMGUI
    auto* variables = GetGlobalVariables();
    if (ImGui::Begin("Camera")) {
        if (ImGui::DragFloat("Height", &height_, 0.1f)) {
            variables->SetValue("Camera", "height", height_);
        }

        if (ImGui::DragFloat("Follow Distance", &followDistance_, 0.1f, 2.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
            variables->SetValue("Camera", "followDistance", followDistance_);
        }

        if (ImGui::DragFloat("Follow Min X", &followMinX_, 0.1f)) {
            variables->SetValue("Camera", "followMinX", followMinX_);
        }

        if (ImGui::DragFloat("Boss Distance", &bossDistance_, 0.1f, 2.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
            variables->SetValue("Camera", "bossDistance", bossDistance_);
        }

        if (ImGui::DragFloat("Boss Target X", &bossTargetX_, 0.1f)) {
            variables->SetValue("Camera", "bossTargetX", bossTargetX_);
        }

        if (ImGui::DragFloat("Follow Response", &followResponse_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
            variables->SetValue("Camera", "followResponse", followResponse_);
        }

        if (ImGui::DragFloat("Boss Response", &bossResponse_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
            variables->SetValue("Camera", "bossResponse", bossResponse_);
        }

        if (ImGui::DragFloat("Boss Transition Time (sec)", &bossTransitionTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
            variables->SetValue("Camera", "bossTransitionTime", bossTransitionTime_);
        }

        if (ImGui::DragFloat("Follow Margin Left", &margin_.left, 0.01f, -10.0f, 0.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
            variables->SetValue("Camera", "marginLeft", margin_.left);
        }

        if (ImGui::DragFloat("Follow Margin Right", &margin_.right, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
            variables->SetValue("Camera", "marginRight", margin_.right);
        }

        if (ImGui::Button("Save Camera")) {
            variables->SaveFile("Camera");
        }

    }

    ImGui::End();
#endif
}
