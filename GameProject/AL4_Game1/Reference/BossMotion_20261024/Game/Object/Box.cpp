#include "Box.h"
#include "Game/Config/CollisionConfig.h"

using namespace NemoEngine;

void Box::Initialize(const Vector3& position) {
    GetTransform() = {};
    GetTransform().translate = position;
    GetTransform().scale = { 0.5f, 0.5f, 0.5f };
    baseTransform_ = GetTransform();
    isParented_ = true;

    SetModel(CreatePrimitiveModel(PrimitiveType::Cube));

    auto& collider = AddCollider( std::make_unique<AABBShape>(Vector3{ 0.5f, 0.5f, 0.5f }));

    collider.SetLayer(CollisionLayer_Enemy);
    collider.SetMask(CollisionLayer_PlayerBullet);
}




void Box::OnDraw() {
    DrawModel(GetModel(), GetTransform());
}

void Box::ApplyVisualTransform(const Transform& parent, const Vector3& offset) {
    Transform visual = baseTransform_;
    visual.translate += offset;
    GetTransform() = isParented_ ? parent * visual : visual;
}
