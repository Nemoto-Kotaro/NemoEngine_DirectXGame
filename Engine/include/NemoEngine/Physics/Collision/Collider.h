#pragma once

#include <NemoEngine/Math/Geometry/Geometry.h>
#include <NemoEngine/Math/Transform/Transform.h>
#include <NemoEngine/Physics/Collision/CollisionShape.h>
#include <cassert>
#include <cstdint>
#include <memory>

namespace NemoEngine {

class Object3D;

// 判定用の形状と位置を保持する
// Transformの更新忘れを注意
class Collider {
	friend class Object3D;
public:
	void SetShape(std::unique_ptr<CollisionShape> shape);
	const CollisionShape* GetShape() const { return shape_.get(); }
	CollisionShapeType GetShapeType() const { assert(shape_); return shape_->GetType(); }

	// Object3D に所有されていない単独の Collider 用。
	void SetWorldTransform(const Transform& transform) { assert(!owner_); worldTransform_ = transform; }
	const Transform& GetWorldTransform() const { return transformSource_ ? *transformSource_ : worldTransform_; }
	Object3D* GetOwner() const { return owner_; }
	void SetOffset(const Vector3& offset) { offset_ = offset; }
	const Vector3& GetOffset() const { return offset_; }

	void SetLayer(uint32_t layer) { layer_ = layer; }
	void SetMask(uint32_t mask) { mask_ = mask; }
	uint32_t GetLayer() const { return layer_; }
	uint32_t GetMask() const { return mask_; }
	void SetEnabled(bool enabled) { isEnabled_ = enabled; }
	bool IsEnabled() const { return isEnabled_; }

	Sphere GetWorldSphere() const;
	void SetSphereRadius(float radius);
	Cylinder GetWorldCylinder() const;
	Ring GetWorldRing() const;
	void SetRingRadii(float innerRadius, float outerRadius);
	void SetRingHalfHeight(float halfHeight);
	AABB GetWorldAABB() const;

private:
	void SetOwner(Object3D* owner, const Transform* transform) { owner_ = owner; transformSource_ = transform; }
	Object3D* owner_ = nullptr;
	const Transform* transformSource_ = nullptr;
	Transform worldTransform_{};
	Vector3 offset_ = { 0.0f, 0.0f, 0.0f };
	uint32_t layer_ = 0;
	uint32_t mask_ = 0;
	bool isEnabled_ = true;
	std::unique_ptr<CollisionShape> shape_;
};

} // namespace NemoEngine
