#include "Box.h"
#include "Boss.h"
#include "Game/Config/CollisionConfig.h"
#include <cmath>
#include <algorithm>

using namespace NemoEngine;

void Box::Initialize(const Vector3& position, Boss* boss) {
    boss_ = boss;
    GetTransform() = {};

    GetTransform().translate = position;
    GetTransform().scale = { 0.5f, 0.5f, 0.5f };

    baseTransform_ = GetTransform();
    isParented_ = true;

    LoadModel("resources/Boss/Cube/Cube.obj");
    damageFlashModel_ = GetModel();
    damageFlashModel_.SetTextureForAllSubMeshes(GetWhiteTexture1x1());
    for (size_t i = 0; i < damageFlashModel_.GetSubMeshCount(); ++i) {
        auto& material = damageFlashModel_.GetMaterial(i);
        material.color = {1.0f, 1.0f, 1.0f, 1.0f};
        material.enableLighting = false;
    }


    auto& collider = AddCollider(std::make_unique<SphereShape>(GetScaledRadius(GetTransform().scale)));

    collider.SetLayer(CollisionLayer_Enemy);
    collider.SetMask(CollisionLayer_Player | CollisionLayer_PlayerBullet);
}




void Box::TakeDamage(int32_t damage, bool isCharged, const Vector3& hitPosition) {
    boss_->TakeDamage(damage, isCharged, hitPosition);
}

float Box::GetScaledRadius(const Vector3& scale) {
    return kRadius * (std::max)({std::abs(scale.x), std::abs(scale.y), std::abs(scale.z)});
}

void Box::OnUpdate() {
    GetColliders().front()->SetSphereRadius(GetScaledRadius(GetTransform().scale));
}

void Box::OnDraw() {
    if (boss_->IsDamageFlashing()) {
        DrawModel(damageFlashModel_, GetTransform());
    } else {
        DrawModel(GetModel(), GetTransform());
    }
}

void Box::DetachFromParent(const Transform& parent) {
    if (!isParented_) {
        return;
    }

    baseTransform_ = parent * baseTransform_;
    isParented_ = false;
    GetTransform() = baseTransform_;
}

bool Box::AttachToParent(const Transform& parent) {
    if (isParented_) {
        return true;
    }

    if (std::abs(parent.scale.x) < 0.000001f || std::abs(parent.scale.y) < 0.000001f || std::abs(parent.scale.z) < 0.000001f) {
        Logger::Log("Box::AttachToParent: parent scale is too close to zero\n");
        return false;
    }

    const Quaternion inverseRotation = QuaternionMath::Inverse(parent.rotation);
    const Vector3 position = QuaternionMath::RotateVector(inverseRotation, baseTransform_.translate - parent.translate);
    baseTransform_.translate = { position.x / parent.scale.x, position.y / parent.scale.y, position.z / parent.scale.z };
    baseTransform_.rotation = inverseRotation * baseTransform_.rotation;
    baseTransform_.scale = { baseTransform_.scale.x / parent.scale.x, baseTransform_.scale.y / parent.scale.y, baseTransform_.scale.z / parent.scale.z };
    isParented_ = true;
    GetTransform() = parent * baseTransform_;
    return true;
}

void Box::ApplyVisualTransform(const Transform& parent, const Vector3& offset) {
    Transform visual = baseTransform_;
    visual.translate += offset;
    GetTransform() = isParented_ ? parent * visual : visual;
}
