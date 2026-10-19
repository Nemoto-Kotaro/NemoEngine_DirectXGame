#include <NemoEngine/Physics/Collision/Collider.h>

namespace NemoEngine {

namespace {
Vector3 GetWorldCenter(const Collider& collider) {
	const Transform& transform = collider.GetWorldTransform();
	// offset は向きに追従する。形状そのものは AABB / Y軸固定円柱のまま回転しない。
	return transform.translate + QuaternionMath::RotateVector(transform.rotation, collider.GetOffset());
}

}

void Collider::SetShape(std::unique_ptr<CollisionShape> shape) {
	assert(shape);
	shape_ = std::move(shape);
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

} // namespace NemoEngine
