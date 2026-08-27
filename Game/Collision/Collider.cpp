#include "Collider.h"
#include "Game/Object/GameObject.h"

using namespace NemoEngine;

namespace {
Vector3 GetWorldCenter(const Collider& collider) {
	assert(collider.GetOwner());
	const Transform& ownerTransform = collider.GetOwner()->GetWorldTransform();
	// offset は所有者の向きに追従する。形状そのものは AABB / Y軸固定円柱のまま回転しない。
	return ownerTransform.translate + QuaternionMath::RotateVector(ownerTransform.rotation, collider.GetOffset());
}

}

void Collider::SetShape(std::unique_ptr<CollisionShape> shape) {
	assert(shape);
	shape_ = std::move(shape);
	debugModel_ = CreatePrimitiveModel(shape_->GetDebugPrimitiveType());
	debugModel_.subMeshes_[0].material.psoName = "Skeleton";
	debugModel_.subMeshes_[0].material.color = { 0.1f, 1.0f, 0.2f, 0.55f };
}

Sphere Collider::GetWorldSphere() const {
	assert(GetShapeType() == CollisionShapeType::Sphere);
	const auto* shape = static_cast<const SphereShape*>(shape_.get());
	return { GetWorldCenter(*this), shape->radius_ };
}

void Collider::SetSphereRadius(float radius) {
	assert(GetShapeType() == CollisionShapeType::Sphere);
	static_cast<SphereShape*>(shape_.get())->radius_ = radius;
}

Cylinder Collider::GetWorldCylinder() const {
	assert(GetShapeType() == CollisionShapeType::Cylinder);
	const auto* shape = static_cast<const CylinderShape*>(shape_.get());
	return { GetWorldCenter(*this), shape->radius_, shape->halfHeight_ };
}

Ring Collider::GetWorldRing() const {
	assert(GetShapeType() == CollisionShapeType::Ring);
	const auto* shape = static_cast<const RingShape*>(shape_.get());
	return { GetWorldCenter(*this), shape->innerRadius_, shape->outerRadius_, shape->halfHeight_ };
}

void Collider::SetRingRadii(float innerRadius, float outerRadius) {
	assert(GetShapeType() == CollisionShapeType::Ring);
	auto* shape = static_cast<RingShape*>(shape_.get());
	shape->innerRadius_ = innerRadius;
	shape->outerRadius_ = outerRadius;
}

void Collider::SetRingHalfHeight(float halfHeight) {
	assert(GetShapeType() == CollisionShapeType::Ring);
	static_cast<RingShape*>(shape_.get())->halfHeight_ = halfHeight;
}

AABB Collider::GetWorldAABB() const {
	assert(GetShapeType() == CollisionShapeType::AABB);
	const auto* shape = static_cast<const AABBShape*>(shape_.get());
	const Vector3 center = GetWorldCenter(*this);
	return { center - shape->halfSize_, center + shape->halfSize_ };
}

void Collider::DebugDraw() {
#ifdef _DEBUG
	if (!isEnabled_ || !owner_ || !shape_) {
		return;
	}

	Transform transform = Transform::Identity();
	switch (GetShapeType()) {
	case CollisionShapeType::Sphere:
	{
		const Sphere sphere = GetWorldSphere();
		transform.scale = { sphere.radius, sphere.radius, sphere.radius };
		transform.translate = sphere.center;
		break;
	}

	case CollisionShapeType::Cylinder:
	{
		const Cylinder cylinder = GetWorldCylinder();
		transform.scale = { cylinder.radius, cylinder.halfHeight, cylinder.radius };
		transform.translate = cylinder.center;
		break;
	}

	case CollisionShapeType::Ring:
	{
		const Ring ring = GetWorldRing();
		transform.scale = { ring.outerRadius, ring.halfHeight, ring.outerRadius };
		transform.translate = ring.center;
		break;
	}

	case CollisionShapeType::AABB:
	{
		const AABB aabb = GetWorldAABB();
		transform.scale = (aabb.max - aabb.min) / 2.0f;
		transform.translate = (aabb.min + aabb.max) / 2.0f;
		break;
	}

	}

	DrawModel(debugModel_, transform);
#endif
}
