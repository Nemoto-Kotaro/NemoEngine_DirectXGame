#pragma once
#include "../GameObject.h"
#include "../Character/BaseCharacter.h"
#include "Engine/NemoEngine.h"
#include "Game/Collision/Collider.h"
#include "Engine/Utility/Easing/Easing.h"
#include <optional>
#include <numbers>
#include <vector>


class Player :public BaseCharacter {
public:
	//=============基本処理=============

	void Initialize(const std::map<std::string, NemoEngine::Model*>& models) override;
	void Update() override;
	void PostUpdate() override;
	void OnCollision(const NemoEngine::CollisionInfo& collisionInfo) override;
	void Draw() override;

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();
	void ConstrainToCircle(const NemoEngine::Vector3& center, float radius);

public:
	//=============行動状態=============

	enum class Behavior {
		kRoot,
		kAttack,
		kHit,
		kDead
	};

	enum class AttacPhase {
		kCharge,
		kAttack,
		kRecovery
	};

public:
	//=============外部設定=============

	void SetCameraTransform(const NemoEngine::Transform* transform) { cameraTransform_ = transform; };
	void SetInputEnabled(bool enabled) { isInputEnabled_ = enabled; }
	void SetMoveSpeedMultiplier(float multiplier) { moveSpeedMultiplier_ = multiplier; }

	//=============体力と被弾=============

	bool TakeDamage(int32_t damage);
	void ApplyKnockback(const NemoEngine::Vector3& direction, float speed, float elevationAngle = 0.0f);
	int32_t GetHealth() const { return health_; }
	int32_t GetMaxHealth() const { return kMaxHealth; }
	bool IsInvincible() const { return invincibleTimer_ > 0.0f; }
	bool IsGrounded() const { return isGrounded_; }
	bool IsDead() const { return isDead_; }
	bool IsDeathMotionFinished() const { return isDeathMotionFinished_; }
	Behavior GetBehavior() const { return behavior_; }
	void StartDeathMotionPreview();

private:
	//=============行動更新=============

	void BehaviorRootInitialize();
	void BehaviorRootUpdate();
	void BehaviorAttackInitialize();
	void BehaviorAttackUpdate();
	void BehaviorHitInitialize();
	void BehaviorHitUpdate();
	void BehaviorDeadInitialize();
	void BehaviorDeadUpdate();
	void RestoreHitMotion();

private:
	void ImGuiSetting();
	void Move();

	void InitializeFloatingGimmick();
	void UpdateFloatingGimmick();
	void UpdateHandsForWeapon();
	void UpdateVerticalMovement();
	void UpdateExternalKnockback();
	void UpdateAttackCollider();
	void UpdateInvincibleBlink();
	bool TryPushOutSideways(const NemoEngine::CollisionInfo& collisionInfo);

private:
	//=============向き制御=============

	void LookRotate(const NemoEngine::Quaternion& targetRotation);

private:
	//=============参照先=============

	const NemoEngine::Transform* cameraTransform_ = nullptr;

private:
	//=============本体とモデル=============

	static const inline char* className = "Player";
	NemoEngine::Transform localTransform_;
	NemoEngine::Vector3 rotatedEdit_;

	const char* playerModelName_ = "Player";
	NemoEngine::Transform playerModelLocalTransform_ = {
		{ 1.0f, 1.0f, 1.0f },
		NemoEngine::QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, std::numbers::pi_v<float>),
		{ 0.0f, 0.0f, 0.0f }
	};
	NemoEngine::Vector3 playerModelRotatedEdit_;
	NemoEngine::Hierarchy playerModelParent_;

	const char* leftHandName_ = "Hand_L";
	NemoEngine::Transform leftHandLocalTransform_ = NemoEngine::Transform::Identity();
	NemoEngine::Hierarchy leftHandParent_;

	const char* rightHandName_ = "Hand_R";
	NemoEngine::Transform rightHandLocalTransform_ = NemoEngine::Transform::Identity();
	NemoEngine::Hierarchy rightHandParent_;

	const char* weaponName = "Weapon";
	NemoEngine::Transform weaponLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.0f,0.0f} };
	NemoEngine::Hierarchy  weaponParent_;
	std::map<std::string, std::vector<NemoEngine::Vector4>> modelBaseColors_;

	//=============効果音=============

	const NemoEngine::Sound* attackSe_ = nullptr;
	const NemoEngine::Sound* jumpSe_ = nullptr;
	const NemoEngine::Sound* damageSe_ = nullptr;
	const NemoEngine::Sound* deathSe_ = nullptr;
	static inline float kAttackSeVolume = 0.85f;
	static inline float kJumpSeVolume = 0.85f;
	static inline float kDamageSeVolume = 0.85f;
	static inline float kDeathSeVolume = 0.85f;

	static inline float kColliderRadius = 0.5f;

	// 地形・ボス本体との押し出しにだけ使う、足元側のCollider。
	Collider terrainCollider_;
	// 拳・衝撃波を受ける、見た目に合わせて高さを変えられるCollider。
	Collider hitCollider_;
	Collider attackCollider_;
	static inline float kHitColliderRadius = 0.5f;
	static inline float kHitColliderOffsetY = 0.35f;

	//=============行動状態=============

	Behavior behavior_ = Behavior::kRoot;
	std::optional<Behavior> behaviorRequest_ = std::nullopt;

	//=============体力と被弾状態=============

	static inline int32_t kMaxHealth = 5;
	static inline float kInvincibleTime = 0.7f;
	static inline float kHitStateTime = 0.2f;
	static inline float kHitTiltAngle = 0.7f;
	static inline float kHitSquashScale = 0.15f;
	static inline float kDeathSpinTime = 0.32f;
	static inline float kDeathFallTime = 0.36f;
	static inline float kDeathSpinAngle = 1.2f * std::numbers::pi_v<float>;
	int32_t health_ = kMaxHealth;
	float invincibleTimer_ = 0.0f;
	static inline float kInvincibleBlinkCycle = 0.12f;
	static constexpr float kInvincibleBlinkBrightness = 0.28f;
	float hitStateTimer_ = 0.0f;
	float deathStateTimer_ = 0.0f;
	bool isDead_ = false;
	bool isDeathMotionFinished_ = false;
	bool isDeathMotionPreview_ = false;
	NemoEngine::Transform deathBaseTransform_;
	EaseSelect deathFallEasing_ = { QUAD, EASE_IN };
	NemoEngine::Transform hitPlayerModelBaseTransform_;
	NemoEngine::Transform hitLeftHandBaseTransform_;
	NemoEngine::Transform hitRightHandBaseTransform_;

	//=============基礎行動=============

	static inline float kCharacterSpeed = 0.2f;
	float moveSpeedMultiplier_ = 1.0f;

	static inline float kFloatingCycle = 1.0f;
	static inline float kFloatingAmplitude = 0.04f;
	static inline float kHandIdleYawAngle = 0.18f;
	static inline NemoEngine::Vector3 kLeftHandIdlePosition = { -0.60f, 0.0f, 0.0f };
	static inline NemoEngine::Vector3 kRightHandIdlePosition = { 0.60f, 0.0f, 0.0f };
	float floatingParameter_ = 0.0f;

	static inline float kGravity = -15.0f;
	static inline float kJumpSpeed = 4.5f;
	NemoEngine::Vector3 velocity_{};
	NemoEngine::Vector3 knockbackVelocity_{};
	static constexpr float kKnockbackDamping = 5.0f;
	bool isExternalKnockbackActive_ = false;
	NemoEngine::Vector3 lastMoveDirection_ = { 0.0f, 0.0f, 1.0f };
	bool isMoving_ = false;
	bool isInputEnabled_ = true;
	bool isGrounded_ = false;

	const float kRotateSpeed = 4.0f;
	const float kMovingDeadZone = 0.4f;

	//=============攻撃行動=============

	AttacPhase attackPhase_;
	float attackPhaseTimer_;
	static inline float kChargeTime = 0.3f;
	static inline float kAttackTime = 0.15f;
	static inline float kRecoveryTime = 0.1f;

	static inline float weaponStartAngle = 0.0f;
	static inline float weaponChargeTargetAngle = 0.0f;
	static inline float weaponAttackTargetAngle = -1.0f;
	static inline float weaponRecoveryTargetAngle = -1.0f;
	static inline NemoEngine::Vector3 kWeaponLeftHandGrip = { 0.0f, 0.58f, 0.0f };
	static inline NemoEngine::Vector3 kWeaponRightHandGrip = { 0.0f, 0.78f, 0.0f };
	static inline float kAttackColliderRadius = 0.85f;
	static inline NemoEngine::Vector3 kAttackColliderWeaponPoint = { 0.0f, 1.0f, 0.0f };

public:
	//=============参照取得=============

	const NemoEngine::Transform& GetWorldTransform() const { return worldTransform_; };
	const NemoEngine::Transform& GetCurrentTransform() const { return localTransform_; }
	Collider* GetTerrainColliderPtr() { return &terrainCollider_; };
	Collider* GetHitColliderPtr() { return &hitCollider_; };
	Collider* GetAttackColliderPtr() { return &attackCollider_; };
	const NemoEngine::Vector3& GetMoveDirection() const { return lastMoveDirection_; }
	bool IsMoving() const { return isMoving_; }
};

