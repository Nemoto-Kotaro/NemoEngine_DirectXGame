#pragma once
#include "../GameObject.h"
#include "Engine/NemoEngine.h"
#include "Game/Collision/Collider.h"
#include <list>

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
	void SetCameraTransform(const Transform* transform) { cameraTransform_ = transform; };

private:
	void Move();

	void InitializeFloatingGimmick();
	void UpdateFloatingGimmick();

private:
	const Transform* cameraTransform_ = nullptr;
private:
	static const inline char* className = "Player";
	Transform localTransform_;
	Vector3 rotatedEdit_;

	Transform bodyWorldTransform_;
	Transform bodyLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.0f,0.0f} };
	Vector3 bodyRotatedEdit_;
	Hierarchy bodyParent_;
	Model bodyModel_;

	Transform headWorldTransform_;
	Transform headLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.13f,0.0f} };
	Vector3 headRotatedEdit_;
	Hierarchy headParent_;
	Model headModel_;

	Transform arm_LWorldTransform_;
	Transform arm_LLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.22f,0.0f,0.0f} };
	Vector3 arm_LRotatedEdit_;
	Hierarchy arm_LParent_;
	Model arm_LModel_;

	Transform arm_RWorldTransform_;
	Transform arm_RLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{-0.22f,0.0f,0.0f} };
	Vector3 arm_RRotatedEdit_;
	Hierarchy  arm_RParent_;
	Model arm_RModel_;


	static inline Vector3 kSize = { 1.0f,1.0f,1.0f };
	static Vector3 GetHalfSize() { return kSize / 2.0f; };
	static inline float kColliderRadius = 0.5f;

	Collider collider_;
	bool isDead_ = false;

	//======基礎行動移動など======

	static inline float kCharacterSpeed = 0.2f;

	static inline float kFloatingCycle = 1.0f;
	static inline float kFloatingHeight = 0.05f;
	static inline float kArmAngle = 0.3f;
	float floatingParameter_ = 0.0f;


public:
	const Transform& GetWorldTransform() const { return worldTransform_; };
	const Vector3& GetSize() const { return kSize; };
	Collider* GetColliderPtr() { return &collider_; };
	bool IsDead() const { return isDead_; };
};

