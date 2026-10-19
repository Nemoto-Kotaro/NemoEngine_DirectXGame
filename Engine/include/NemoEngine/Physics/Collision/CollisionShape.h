#pragma once

#include <NemoEngine/Math/Vector/Vector.h>

namespace NemoEngine {

enum class CollisionShapeType {
	Sphere,
	Cylinder,
	Ring,
	AABB,
};

class CollisionShape {
public:
	virtual ~CollisionShape() = default;
	virtual CollisionShapeType GetType() const = 0;
};

class SphereShape final : public CollisionShape {
public:
	explicit SphereShape(float radius) : radius_(radius) {}
	CollisionShapeType GetType() const override { return CollisionShapeType::Sphere; }
	float radius_ = 0.5f;
};

class CylinderShape final : public CollisionShape {
public:
	CylinderShape(float radius, float halfHeight) : radius_(radius), halfHeight_(halfHeight) {}
	CollisionShapeType GetType() const override { return CollisionShapeType::Cylinder; }
	float radius_ = 0.5f;
	float halfHeight_ = 0.5f;
};

// Y軸固定の輪状判定。用途の名前（衝撃波など）はGame側が決める。
class RingShape final : public CollisionShape {
public:
	RingShape(float innerRadius, float outerRadius, float halfHeight) :
		innerRadius_(innerRadius), outerRadius_(outerRadius), halfHeight_(halfHeight) {}
	CollisionShapeType GetType() const override { return CollisionShapeType::Ring; }
	float innerRadius_ = 0.0f;
	float outerRadius_ = 0.5f;
	float halfHeight_ = 0.5f;
};

class AABBShape final : public CollisionShape {
public:
	explicit AABBShape(const Vector3& halfSize) : halfSize_(halfSize) {}
	CollisionShapeType GetType() const override { return CollisionShapeType::AABB; }
	Vector3 halfSize_ = { 0.5f, 0.5f, 0.5f };
};

} // namespace NemoEngine
