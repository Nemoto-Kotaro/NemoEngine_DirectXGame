#include "CameraController.h"
#include "Player.h"
#include <algorithm>
#include <cmath>
using namespace NemoEngine;

void CameraController::Initialize(Camera* camera) { camera_ = camera; }

void CameraController::Reset() {
    Transform transform = camera_->GetTransform();
    transform.translate = target_->GetWorldPosition() + targetOffset_;
    camera_->SetTransform(transform);
    camera_->UpdateMatrix();
}

void CameraController::Update() {
    Transform transform = camera_->GetTransform();
    const Vector3 position = target_->GetWorldPosition();
    targetTransform = position + targetOffset_ + target_->GetVelocity() * kVelocityBias;

    if (mode_ == Mode::kFollow) {
        transform.translate = Vector3Math::Lerp(transform.translate, targetTransform, kInterpolationRate);
        transform.translate.x = std::clamp(transform.translate.x, position.x + margin.left, position.x + margin.right);
    } else {
        transform.translate.y = std::lerp(transform.translate.y, targetTransform.y, kInterpolationRate);
        if (isScroll_) {
            transform.translate.x += kScrollSpeed / 60.0f; 
        }
    }

    transform.translate.y = std::clamp(transform.translate.y, position.y + margin.bottom, position.y + margin.top);
    transform.translate.x = std::clamp(transform.translate.x, movableArea_.left, movableArea_.right);
    transform.translate.y = std::clamp(transform.translate.y, movableArea_.bottom, movableArea_.top);

    if (mode_ == Mode::kForcedScroll) {
        const float halfHeight = (position.z - transform.translate.z) * std::tan(camera_->GetFovY() * 0.5f);
        const Vector2 resolution = GetResolution();
        target_->ScrollPush(transform.translate, halfHeight * resolution.x / resolution.y);
    }

    camera_->SetTransform(transform);
    camera_->UpdateMatrix();
}
