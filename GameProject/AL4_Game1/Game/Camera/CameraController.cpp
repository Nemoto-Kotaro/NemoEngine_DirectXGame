#include "CameraController.h"
#include "CameraArea.h"
#include "../Object/Player.h"


#include <cassert>
#include <algorithm>
#include <cmath>
#ifdef USE_IMGUI
#include <imgui.h>
#endif
using namespace NemoEngine;

void CameraController::Initialize(Camera* camera, Player* target) {
    assert(camera && target);
    camera_ = camera;
    target_ = target;
    referenceRotation_ = camera_->GetTransform().rotation;
    RegisterGlobalVariables();
    ApplyGlobalVariables();
    movableArea_.left = target_->GetTransform().translate.x;
    SnapTo({movableArea_.left, height_, -followDistance_});
    startLeft_ = movableArea_.left - GetViewHalfSize().x;
}

void CameraController::Update() {
    ApplyGlobalVariables();
    target_->ScrollPushLeft(startLeft_);
    const Vector3 focus{target_->GetTransform().translate.x, height_, -followDistance_};
    const float followRate = 1.0f - std::exp(-followSharpness_ * GetDeltaTime());
    Vector3 position = Vector3Math::Lerp(camera_->GetTransform().translate, focus, followRate);
    position.x = std::clamp(position.x, focus.x + margin_.left, focus.x + margin_.right);
    position.x = std::clamp(position.x, movableArea_.left, movableArea_.right);
    SnapTo(position);
    DebugImGui();
}

void CameraController::UpdateBossBattle() {
    ApplyGlobalVariables();
    const Vector3 targetPosition{bossTargetX_, height_, -bossDistance_};
    const float followRate = 1.0f - std::exp(-bossSharpness_ * GetDeltaTime());
    const Vector3 position = Vector3Math::Lerp(camera_->GetTransform().translate, targetPosition, followRate);
    SnapTo(position);
    const float angle = QuaternionMath::Angle(referenceRotation_, camera_->GetTransform().rotation);
    CameraArea area;
    if (angle <= AngleMath::DegreeToRadian(45.0f) + 0.000001f && area.Update(*camera_, target_->GetTransform().translate.z)) target_->ScrollPush(area);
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
    position.y = height_;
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
    variables->AddItem("Camera", "bossDistance", bossDistance_);
    variables->AddItem("Camera", "bossTargetX", bossTargetX_);
    variables->AddItem("Camera", "followSharpness", followSharpness_);
    variables->AddItem("Camera", "bossSharpness", bossSharpness_);
    variables->AddItem("Camera", "marginLeft", margin_.left);
    variables->AddItem("Camera", "marginRight", margin_.right);
}

void CameraController::ApplyGlobalVariables() {
    auto* variables = GetGlobalVariables();
    variables->ApplyValue("Camera", "height", height_);
    variables->ApplyValue("Camera", "followDistance", followDistance_);
    variables->ApplyValue("Camera", "bossDistance", bossDistance_);
    variables->ApplyValue("Camera", "bossTargetX", bossTargetX_);
    variables->ApplyValue("Camera", "followSharpness", followSharpness_);
    variables->ApplyValue("Camera", "bossSharpness", bossSharpness_);
    variables->ApplyValue("Camera", "marginLeft", margin_.left);
    variables->ApplyValue("Camera", "marginRight", margin_.right);
}

void CameraController::DebugImGui() {
#ifdef USE_IMGUI
    auto* variables = GetGlobalVariables();
    if (ImGui::Begin("Camera")) {
        if (ImGui::DragFloat("Height", &height_, 0.1f)) variables->SetValue("Camera", "height", height_);
        if (ImGui::DragFloat("Follow Distance", &followDistance_, 0.1f, 2.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Camera", "followDistance", followDistance_);
        if (ImGui::DragFloat("Boss Distance", &bossDistance_, 0.1f, 2.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Camera", "bossDistance", bossDistance_);
        if (ImGui::DragFloat("Boss Target X", &bossTargetX_, 0.1f)) variables->SetValue("Camera", "bossTargetX", bossTargetX_);
        if (ImGui::DragFloat("Follow Sharpness", &followSharpness_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Camera", "followSharpness", followSharpness_);
        if (ImGui::DragFloat("Boss Sharpness", &bossSharpness_, 0.1f, 0.1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Camera", "bossSharpness", bossSharpness_);
        if (ImGui::DragFloat("Follow Margin Left", &margin_.left, 0.01f, -10.0f, 0.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Camera", "marginLeft", margin_.left);
        if (ImGui::DragFloat("Follow Margin Right", &margin_.right, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) variables->SetValue("Camera", "marginRight", margin_.right);
    }
    ImGui::End();
#endif
}
