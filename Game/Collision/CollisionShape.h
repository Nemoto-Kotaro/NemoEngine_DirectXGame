#pragma once
#include "Engine/NemoEngine.h"

// Collider から形状の情報だけを分離する。
// 形状を増やす場合は、この基底クラスを継承して ShapeType とデバッグ用プリミティブを定義する。
enum class CollisionShapeType {
	Sphere,
	Cylinder,
	AABB,
};

//球の当たり判定
class CollisionShape {
public:
	virtual ~CollisionShape() = default;
	virtual CollisionShapeType GetType() const = 0;
	virtual NemoEngine::PrimitiveType GetDebugPrimitiveType() const = 0;
};

class SphereShape final : public CollisionShape {
public:
	explicit SphereShape(float radius) : radius_(radius) {}

	CollisionShapeType GetType() const override { return CollisionShapeType::Sphere; }
	NemoEngine::PrimitiveType GetDebugPrimitiveType() const override { return NemoEngine::PrimitiveType::Sphere; }

	float radius_ = 0.5f;
};

//円柱の当たり判定
class CylinderShape final : public CollisionShape {
public:
	CylinderShape(float radius, float halfHeight) : radius_(radius), halfHeight_(halfHeight) {}

	CollisionShapeType GetType() const override { return CollisionShapeType::Cylinder; }
	NemoEngine::PrimitiveType GetDebugPrimitiveType() const override { return NemoEngine::PrimitiveType::Cylinder; }

	float radius_ = 0.5f;
	float halfHeight_ = 0.5f;
};

//AABBのコライダー
class AABBShape final : public CollisionShape {
public:
	explicit AABBShape(const NemoEngine::Vector3& halfSize) : halfSize_(halfSize) {}

	CollisionShapeType GetType() const override { return CollisionShapeType::AABB; }
	NemoEngine::PrimitiveType GetDebugPrimitiveType() const override { return NemoEngine::PrimitiveType::Cube; }

	NemoEngine::Vector3 halfSize_ = { 0.5f, 0.5f, 0.5f };
};
