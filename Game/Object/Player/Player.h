#pragma once
#include "../GameObject.h"
#include "Engine/NemoEngine.h"
#include "Game/Collision/Collider.h"
#include <list>
class BulletManager;
class LockOn;

class Player :public GameObject {
public:

	void Initialize(BulletManager* bulletManger, Transform* parent, Camera* camera);
	void Update() override;
	void PostUpdate() override;
	void Draw() override;
	void OnCollision() override;

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

public:
	void SetLockOn(LockOn* lockOn) { lockOn_ = lockOn; };


private:
	void Move();
	void Rotate();
	void Attack();

private:
	BulletManager* bulletManger_ = nullptr; 
	LockOn* lockOn_ = nullptr;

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

	const float kMoveLimitX = 7.0f;
	const float kMoveLimitY = 4.0f;

	static inline float kRotSpeed = 1.0f;


	//======弾======
	static inline float kBulletSpeed = 10.0f;


	//======3dレティクル======

	static inline float kDistancePlayerTo3DReticle = 8.0f;
	Model reticleModel_;
	static constexpr uint32_t kReticleCount = 3;
	Transform reticleTransform_[kReticleCount];


	//======2dレティクル======

	Vector2 reticle2dPosition_;


public:
	const Transform& GetWorldTransform() const { return worldTransform_; };
	const Vector3& GetSize() const { return kSize; };
	Collider* GetColliderPtr() { return &collider_; };
	bool IsDead() const { return isDead_; };

	Vector2 Get2DReticlePosition() const { return reticle2dPosition_; };
};

