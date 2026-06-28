#pragma once
#include "../GameObject.h"
#include "../Character/BaseCharacter.h"
#include "Engine/NemoEngine.h"
#include "Game/Collision/Collider.h"
#include <list>
#include <optional>
#include <numbers>


class Player :public BaseCharacter {
public:

	void Initialize(const std::map<std::string, Model*>& models) override;
	void Update() override;
	void PostUpdate() override;
	void OnCollision() override;
	void Draw() override;

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

public:
	enum class Behavior {
		kRoot,
		kAttack
	};

	enum class AttacPhase {
		kCharge,
		kAttack,
		kRecovery
	};

public:
	void SetCameraTransform(const Transform* transform) { cameraTransform_ = transform; };

private:
	void BehaviorRootInitialize();
	void BehaviorRootUpdate();
	void BehaviorAttackInitialize();
	void BehaviorAttackUpdate();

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

	const char* bodyName = "Body";
	Transform bodyLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.0f,0.0f} };
	Vector3 bodyRotatedEdit_;
	Hierarchy bodyParent_;

	const char* headName = "Head";
	Transform headLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.13f,0.0f} };
	Vector3 headRotatedEdit_;
	Hierarchy headParent_;

	const char* arm_LName = "Arm_L";
	Transform arm_LLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.22f,0.0f,0.0f} };
	Vector3 arm_LRotatedEdit_;
	Hierarchy arm_LParent_;

	const char* arm_RName = "Arm_R";
	Transform arm_RLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{-0.22f,0.0f,0.0f} };
	Vector3 arm_RRotatedEdit_;
	Hierarchy  arm_RParent_;

	const char* weaponName = "Weapon";
	Transform weaponLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.0f,0.0f} };
	Hierarchy  weaponParent_;

	static inline Vector3 kSize = { 1.0f,1.0f,1.0f };
	static Vector3 GetHalfSize() { return kSize / 2.0f; };
	static inline float kColliderRadius = 0.5f;

	Collider collider_;
	bool isDead_ = false;

	Behavior behavior_ = Behavior::kRoot;
	std::optional<Behavior> behaviorRequest_ = std::nullopt;


	//======基礎行動移動など======

	static inline float kCharacterSpeed = 0.2f;

	static inline float kFloatingCycle = 1.0f;
	static inline float kFloatingHeight = 0.05f;
	static inline float kArmAngle = 0.3f;
	float floatingParameter_ = 0.0f;
	//======攻撃行動など======

	AttacPhase attackPhase_;
	float attackPhaseTimer_;
	static inline float kChargeTime = 0.3f;
	static inline float kAttackTime = 0.15f;
	static inline float kRecoveryTime = 0.1f;

	static inline float startAngle_ = 0.5f * std::numbers::pi_v<float>;
	static inline float chargeTargetAngle_ = -0.25f * std::numbers::pi_v<float>;
	static inline float attackTargetAngle_ = 0.5f * std::numbers::pi_v<float>;
	static inline float  recoveryTargetAngle_ = 0.5f * std::numbers::pi_v<float>;

public:
	const Transform& GetWorldTransform() const { return worldTransform_; };
	const Vector3& GetSize() const { return kSize; };
	Collider* GetColliderPtr() { return &collider_; };
	bool IsDead() const { return isDead_; };
};

