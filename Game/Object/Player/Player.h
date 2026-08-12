#pragma once
#include "../GameObject.h"
#include "../Character/BaseCharacter.h"
#include "Engine/NemoEngine.h"
#include "Game/Collision/Collider.h"
#include <list>
#include <optional>
#include <numbers>
class LockOn;


class Player :public BaseCharacter {
public:

	void Initialize(const std::map<std::string, NemoEngine::Model*>& models) override;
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
	void SetCameraTransform(const NemoEngine::Transform* transform) { cameraTransform_ = transform; };

private:
	void BehaviorRootInitialize();
	void BehaviorRootUpdate();
	void BehaviorAttackInitialize();
	void BehaviorAttackUpdate();

private:
	void ImGuiSetting();
	void Move();

	void InitializeFloatingGimmick();
	void UpdateFloatingGimmick();

private:
	void LookAtLockOnTarget();
	void LookRotate(const NemoEngine::Quaternion& targetRotation);
private:
	const NemoEngine::Transform* cameraTransform_ = nullptr;
	const LockOn* lockOn_ = nullptr;
	NemoEngine::Vector3 lockOnDir_;
	bool hasLockOn_ = false;

private:
	static const inline char* className = "Player";
	NemoEngine::Transform localTransform_;
	NemoEngine::Vector3 rotatedEdit_;

	const char* bodyName = "Body";
	NemoEngine::Transform bodyLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.0f,0.0f} };
	NemoEngine::Vector3 bodyRotatedEdit_;
	NemoEngine::Hierarchy bodyParent_;

	const char* headName = "Head";
	NemoEngine::Transform headLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.13f,0.0f} };
	NemoEngine::Vector3 headRotatedEdit_;
	NemoEngine::Hierarchy headParent_;

	const char* arm_LName = "Arm_L";
	NemoEngine::Transform arm_LLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.22f,0.0f,0.0f} };
	NemoEngine::Vector3 arm_LRotatedEdit_;
	NemoEngine::Hierarchy arm_LParent_;

	const char* arm_RName = "Arm_R";
	NemoEngine::Transform arm_RLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{-0.22f,0.0f,0.0f} };
	NemoEngine::Vector3 arm_RRotatedEdit_;
	NemoEngine::Hierarchy  arm_RParent_;

	const char* weaponName = "Weapon";
	NemoEngine::Transform weaponLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.0f,0.0f} };
	NemoEngine::Hierarchy  weaponParent_;

	static inline NemoEngine::Vector3 kSize = { 1.0f,1.0f,1.0f };
	static NemoEngine::Vector3 GetHalfSize() { return kSize / 2.0f; };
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

	const float kRotateSpeed = 4.0f;
	const float kMovingDeadZone = 0.4f;

	//======攻撃行動など======

	AttacPhase attackPhase_;
	float attackPhaseTimer_;
	static inline float kChargeTime = 0.3f;
	static inline float kAttackTime = 0.15f;
	static inline float kRecoveryTime = 0.1f;

	static inline float startAngle = 0.5f;
	static inline float chargeTargetAngle = -0.25f;
	static inline float attackTargetAngle = 0.5f;
	static inline float  recoveryTargetAngle = 0.5f;

public:
	const NemoEngine::Transform& GetWorldTransform() const { return worldTransform_; };
	const NemoEngine::Vector3& GetSize() const { return kSize; };
	Collider* GetColliderPtr() { return &collider_; };
	bool IsDead() const { return isDead_; };
	void SetLockOn(const LockOn* lockOn) { lockOn_ = lockOn; };
};

