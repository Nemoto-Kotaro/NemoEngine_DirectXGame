#pragma once
#include "Engine/NemoEngine.h"
#include "CollisionConfig.h"
class GameObject;

class Collider {
private:
	float radius_ = 0.5f;
	GameObject* owner_ = nullptr;
	NemoEngine::Vector3 offset_ = { 0.0f,0.0f,0.0f };
	uint32_t layer_ = 0;
	uint32_t mask_ = 0;
public:
	float GetRadius() const { return radius_; };
	void SetRadius(float radius) { radius_ = radius; };
	GameObject* GetOwner() const { return owner_; }
	void SetOwner(GameObject* owner) { owner_ = owner; }
	void SetOffset(const NemoEngine::Vector3& offset) { offset_ = offset; };

	void SetLayer(uint32_t layer) { layer_ = layer; };
	void SetMask(uint32_t mask) { mask_ = mask; };
	uint32_t GetLayer() const { return layer_; };
	uint32_t GetMask()const { return mask_; };
};

