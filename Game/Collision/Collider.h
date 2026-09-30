#pragma once
#include <NemoEngine/NemoEngine.h>
#include "CollisionConfig.h"
#include "CollisionShape.h"
#include <memory>
class GameObject;

class Collider {
private:
	GameObject* owner_ = nullptr;
	NemoEngine::Vector3 offset_ = { 0.0f,0.0f,0.0f };
	uint32_t layer_ = 0;
	uint32_t mask_ = 0;
	bool isEnabled_ = true;
	std::unique_ptr<CollisionShape> shape_;
	NemoEngine::Model debugModel_;
public:
	void SetShape(std::unique_ptr<CollisionShape> shape);
	const CollisionShape* GetShape() const { return shape_.get(); }
	CollisionShapeType GetShapeType() const { assert(shape_); return shape_->GetType(); }

	GameObject* GetOwner() const { return owner_; }
	void SetOwner(GameObject* owner) { owner_ = owner; }
	void SetOffset(const NemoEngine::Vector3& offset) { offset_ = offset; };
	const NemoEngine::Vector3& GetOffset() const { return offset_; }

	void SetLayer(uint32_t layer) { layer_ = layer; };
	void SetMask(uint32_t mask) { mask_ = mask; };
	uint32_t GetLayer() const { return layer_; };
	uint32_t GetMask()const { return mask_; };
	void SetEnabled(bool enabled) { isEnabled_ = enabled; }
	bool IsEnabled() const { return isEnabled_; }

	NemoEngine::Sphere GetWorldSphere() const;
	void SetSphereRadius(float radius);
	NemoEngine::Cylinder GetWorldCylinder() const;
	NemoEngine::Ring GetWorldRing() const;
	void SetRingRadii(float innerRadius, float outerRadius);
	void SetRingHalfHeight(float halfHeight);
	NemoEngine::AABB GetWorldAABB() const;

	// 呼び出されたときだけ Skeleton PSO でワイヤーフレームを描画する。
	void DebugDraw();
};

