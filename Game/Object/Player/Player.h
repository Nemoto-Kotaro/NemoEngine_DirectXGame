#pragma once
#include "../GameObject.h"
#include "Engine/NemoEngine.h"
#include "Game/Collision/Collider.h"
#include <list>
class BulletManager;
class LockOn;

class Player :public GameObject {
public:

	void Initialize();
	void Update() override;
	void PostUpdate() override;
	void Draw() override;
	void OnCollision() override;

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

public:


private:
	void Move();

private:

private:
	static const inline char* className = "Player";

	Transform localTransform_;
	Hierarchy parent_;
	Camera* camera_;

	Model model_;
	Texture texture_;
	static inline Vector3 kSize = { 1.0f,1.0f,1.0f };
	static Vector3 GetHalfSize() { return kSize / 2.0f; };
	static inline float kColliderRadius = 0.5f;

	Collider collider_;
	bool isDead_ = false;

	//======基礎行動移動など======

	static inline float kCharacterSpeed = 0.2f;



public:
	const Transform& GetWorldTransform() const { return worldTransform_; };
	const Vector3& GetSize() const { return kSize; };
	Collider* GetColliderPtr() { return &collider_; };
	bool IsDead() const { return isDead_; };
};

