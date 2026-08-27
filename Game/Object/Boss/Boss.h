#pragma once
#include "Game/Object/Character/BaseCharacter.h"
#include "Game/Collision/Collider.h"
#include "Engine/NemoEngine.h"
#include "Engine/AI/BehaviorTree/BehaviorTree.h"
#include "Game/System/LookOn/LockOn.h"
#include <array>

// 現段階では「積まれた見た目」を担当するボス本体。
// コマのHP・吹き飛び・落下状態は、ここへ後から追加していく。
class Boss : public BaseCharacter {
public:
	//=============基本処理=============
	void Initialize(const std::map<std::string, NemoEngine::Model*>& models) override;
	void Update() override;
	void Draw() override;
	void OnCollision(const NemoEngine::CollisionInfo& collisionInfo) override;
	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();
	void StartKomaSpawn();
	void SetStackedState();
	void StartGameOverBehavior();
	void StartBattle() { isBattleStartWaiting_ = false; }
	void SetDisplayTransform(const NemoEngine::Transform& transform) { displayTransform_ = transform; }
	void SetPlayerTransform(const NemoEngine::Transform* transform) { playerTransform_ = transform; }
	bool ConsumeKomaSpawnImpact();
	bool ConsumeHeadFallImpact();
	bool ConsumeHeadSlamImpact(NemoEngine::Vector3& position);
	bool ConsumeDefeatRequest();
	bool ConsumeAttackHit();
	bool ConsumeKomaHitEffect(NemoEngine::Vector3& position, NemoEngine::Vector3& direction);
	bool ConsumeDefeatStarEffect(NemoEngine::Vector3& position);
	bool HitKoma(const Collider* collider, const NemoEngine::Vector3& direction, const NemoEngine::Vector3& contactPoint);
	bool HitByAttack(const NemoEngine::CollisionInfo& collisionInfo, const NemoEngine::Vector3& direction);
	void SetArenaBoundary(const NemoEngine::Vector3& center, float radius);

	//=============参照取得=============
	std::array<Collider*, 10> GetKomaColliders();
	Collider* GetHeadCollider() { return &headCollider_; }
	Collider* GetBlockingCollider() { return &blockingCollider_; }
	std::array<Collider*, 2> GetFistColliders();
	std::array<Collider*, 2> GetHandBodyColliders();
	int32_t GetFistDamage() const { return kFistDamage; }
	int32_t GetHealth() const { return health_; }
	int32_t GetMaxHealth() const { return kMaxHealth; }
	bool ConsumeShockWaveRequest(NemoEngine::Vector3& position);
	bool IsFinalLaunchActive() const { return finalDefeatPhase_ == FinalDefeatPhase::kFinalLaunch; }
	bool IsHandEntranceActive() const { return isHandsEntranceActive_; }
	bool IsBattleStartWaiting() const { return isBattleStartWaiting_; }
	bool IsBattleIntroActive() const { return isInitialBattleSequenceActive_ || isHandsEntranceActive_ || isBattleStartWaiting_; }
	bool IsFinalLaunchCameraActive() const {
		return IsFinalLaunchActive() && finalDefeatTimer_ < kFinalLaunchTime * 0.86f + kFinalStarCameraHoldTime;
	}
	const NemoEngine::Vector3& GetFinalLaunchDirection() const { return finalDefeatDirection_; }
	std::array<LockOnTarget, 2> GetLockOnTargets() const;

private:
	//=============出現演出=============
	enum class SpawnPhase {
		kHeadOnly,
		kInterval,
		kRising,
		kComplete,
	};

	enum class KomaState {
		kStacked,
		kLaunched,
		kFalling,
		kHidden,
	};

	struct FallingMotion {
		float delay = 0.0f;
		float elapsedTime = 0.0f;
		float startY = 0.0f;
		float targetY = 0.0f;
		bool isImpactNotified = false;
	};

	void SetStackTransforms();
	void SetHeadOnlyTransform();
	void BeginKomaRise();
	void UpdateKomaSpawn();
	void UpdateKomaStates();
	void LaunchKoma(size_t index, const NemoEngine::Vector3& direction);
	void StartFallingKoma(size_t index, float delay);
	void StartFallingHead(float delay);
	void StartPendingStackFall();
	void UpdateFallingKoma(size_t index);
	void UpdateFallingHead();
	size_t GetLowestStackedKomaIndex() const;
	void ConfigureBlockingCollider();
	void EnableStackColliders(bool enabled);
	void BeginFistRaise();
	NemoEngine::NodeState UpdateFistAttack();
	void BeginRocketPunch();
	NemoEngine::NodeState UpdateRocketPunch();
	NemoEngine::NodeState UpdateAlternatingSlam();
	NemoEngine::NodeState UpdateDoubleRocketPunch();
	NemoEngine::NodeState UpdatePincerAttack();
	NemoEngine::NodeState UpdateTripleShockWave();
	NemoEngine::NodeState UpdateOrbitHandsAttack();
	NemoEngine::NodeState UpdateChaseBlockAttack();
	NemoEngine::NodeState UpdateKomaShotAttack();
	void CancelKomaShotPreparation();
	NemoEngine::NodeState UpdateScriptedAttack(int32_t attackType);
	void BeginScriptedAttack(int32_t attackType);
	void FinishScriptedAttack();
	void ReflectShotKoma(size_t index, const NemoEngine::Vector3& attackDirection);
	void HitBossWithReflectedKoma(size_t index);
	size_t GetStackedKomaCount() const;
	void StopFistAttack();
	void UpdateFistColliders();
	void UpdateHandFormation();
	void StartHandsEntrance();
	void UpdateHandsEntrance();
	void StartHandReturn();
	void StartHandReturn(size_t handIndex);
	void UpdateHandReturn();
	NemoEngine::Vector3 GetHandHomePosition(size_t handIndex) const;
	NemoEngine::Quaternion GetHandIdleRotation(size_t handIndex) const;
	NemoEngine::Quaternion GetHandFacingRotation(const NemoEngine::Vector3& direction) const;
	void SmoothHandRotation(NemoEngine::Transform& transform, const NemoEngine::Quaternion& targetRotation) const;
	NemoEngine::Vector3 GetRocketPunchChargePosition() const;
	void StartHandsFall();
	void UpdateHandsFall();
	void StartHeadHitReaction(const NemoEngine::Vector3& direction);
	void UpdateHeadHitReaction();
	void StartFinalStagger(const NemoEngine::Vector3& direction);
	void StartFinalLaunch(const NemoEngine::Vector3& direction);
	void UpdateFinalDefeat();
	void UpdateMovement();
	void UpdateFacingPlayer();
	void UpdateBounceMovement();
	void UpdateCircleMovement();
	void UpdateKeepDistanceMovement();
	void UpdatePlayerOrbitMovement();
	void MoveBoss(const NemoEngine::Vector3& delta);
	void ResetMovementState();
	float GetMovementBoundaryRadius() const;
	void DrawMovementBoundary() const;
	void DrawFistTargetMarker();
	void DrawRocketPunchTelegraph();
	float GetKomaShotBlinkAlpha() const;
	NemoEngine::Transform MakeDisplayTransform(const NemoEngine::Transform& transform) const;
	void ImGuiSetting();

	//=============モデル寸法=============
	static const inline char* className = "Boss";
	static constexpr size_t kMaxKomaCount = 10;
	static constexpr size_t kHandCount = 2;
	static constexpr int32_t kMaxHealth = 4;
	static constexpr std::array<size_t, kMaxHealth> kPhaseKomaCounts = { 3, 5, 7, 10 };
	// OBJを確認した実寸。通常コマは原点中心、頭コマは下端が原点から -0.525 の位置
	static constexpr float kKomaHeight = 1.075f;
	static constexpr float kKomaHalfHeight = kKomaHeight * 0.5f;
	static constexpr float kKomaRadius = 2.0f;
	static constexpr float kKomaLockOnRadius = 2.1f;
	static constexpr float kHeadLockOnRadius = 2.5f;
	static constexpr float kHeadBottomFromOrigin = 0.525f;
	static constexpr float kHeadHalfHeight = 1.558f;
	static constexpr float kHeadCenterFromOrigin = 1.033f;
	static constexpr float kHandMinimumHomeHeight = 2.0f;
	static constexpr float kHandHeadHeightOffsetAtThreeKoma =
		kKomaHeight * 3.0f + kHeadBottomFromOrigin - kHandMinimumHomeHeight;

	//=============モデルと当たり判定=============
	static constexpr const char* kKomaModelName = "Koma";
	static constexpr const char* kKomaHeadModelName = "KomaHead";
	static constexpr const char* kLeftHandModelName = "LeftHand";
	static constexpr const char* kRightHandModelName = "RightHand";
	static constexpr const char* kBehaviorTreeFilePath = "resources/AIAssets/Boss.json";
	std::array<NemoEngine::Transform, kMaxKomaCount> komaTransforms_;
	NemoEngine::Transform headTransform_;
	NemoEngine::Transform displayTransform_;
	std::array<Collider, kMaxKomaCount> komaColliders_;
	Collider headCollider_;
	Collider blockingCollider_;
	struct Hand {
		NemoEngine::Transform transform;
		NemoEngine::Vector3 homePosition{};
		NemoEngine::Vector3 entranceStartPosition{};
		NemoEngine::Vector3 fallVelocity{};
		Collider collider;
		Collider bodyCollider;
		bool isReturning = false;
		bool isEntering = false;
		bool isFalling = false;
		bool isFallen = false;
	};
	std::array<Hand, kHandCount> hands_;
	NemoEngine::Sprite fistTargetMarkerSprite_;
	NemoEngine::Sprite rocketPunchTelegraphSprite_;
	const NemoEngine::Transform* playerTransform_ = nullptr;

	//=============出現演出の状態=============
	SpawnPhase spawnPhase_ = SpawnPhase::kHeadOnly;
	std::array<bool, kMaxKomaCount> isKomaVisible_{};
	std::array<NemoEngine::Vector3, kMaxKomaCount> komaStartPositions_{};
	NemoEngine::Vector3 headStartPosition_{};
	size_t spawnedKomaCount_ = 0;
	size_t activeKomaCount_ = kPhaseKomaCounts[0];
	size_t nextKomaCount_ = kPhaseKomaCounts[0];
	int32_t health_ = kMaxHealth;
	int32_t phaseIndex_ = 0;
	bool isAwakened_ = false;
	bool isDefeated_ = false;
	bool isDefeatRequested_ = false;
	bool isHandsEntranceActive_ = false;
	bool areHandsVisible_ = false;
	bool isBattleStartWaiting_ = false;
	bool isInitialBattleSequenceActive_ = false;
	bool hasIntroHandsStarted_ = false;
	float handEntranceTimer_ = 0.0f;
	size_t pendingStackFallLaunchIndex_ = kMaxKomaCount;
	float spawnTimer_ = 0.0f;
	static inline float kSpawnInterval = 0.12f;
	static inline float kSpawnRiseTime = 0.22f;
	bool isKomaSpawnImpact_ = false;
	bool isHeadFallImpact_ = false;
	bool isAttackHit_ = false;
	bool isKomaHitEffect_ = false;
	NemoEngine::Vector3 komaHitEffectPosition_{};
	NemoEngine::Vector3 komaHitEffectDirection_{};
	bool isShockWaveRequested_ = false;
	NemoEngine::Vector3 shockWaveRequestPosition_{};
	bool isDefeatStarRequested_ = false;
	bool hasDefeatStarEmitted_ = false;
	bool isDefeatHeadHidden_ = false;
	NemoEngine::Vector3 defeatStarPosition_{};

	//=============討伐演出=============
	enum class FinalDefeatPhase {
		kNone,
		kStaggerLaunch,
		kBalance,
		kFinalLaunch,
	};
	FinalDefeatPhase finalDefeatPhase_ = FinalDefeatPhase::kNone;
	NemoEngine::Transform finalDefeatStartTransform_;
	NemoEngine::Transform finalDefeatTargetTransform_;
	NemoEngine::Vector3 finalDefeatDirection_{};
	float finalDefeatTimer_ = 0.0f;
	static inline float kFinalStaggerTime = 0.48f;
	static inline float kFinalStaggerEdgeInset = 3.5f;
	static inline float kFinalBalanceHeightOffset = 0.25f;
	static inline float kFinalBalanceAmplitude = 0.22f;
	static inline float kFinalBalanceFrequency = 4.5f;
	static inline float kFinalBalanceTiltAngle = 0.24f;
	static inline float kFinalLaunchTime = 1.50f;
	static inline float kFinalLaunchSpeed = 32.0f;
	static inline float kFinalStarCameraHoldTime = 0.50f;
	static inline float kFinalStarWaitTime = 0.70f;
	static inline float kHandFallGravity = -24.0f;

	//=============頭被弾リアクション=============

	enum class HeadHitReactionPhase {
		kInactive,
		kKnockback,
		kStun,
		kSlam,
		kRecover,
		kIntroJumpSpin,
		kIntroWaitHands,
		kIntroWaitKoma,
	};
	HeadHitReactionPhase headHitReactionPhase_ = HeadHitReactionPhase::kInactive;
	NemoEngine::Transform headHitBaseTransform_;
	NemoEngine::Transform headSlamStartTransform_;
	NemoEngine::Vector3 headHitDirection_{};
	float headHitReactionTimer_ = 0.0f;
	static inline float kHeadHitKnockbackTime = 0.10f;
	static inline float kHeadHitStunTime = 0.45f;
	static inline float kHeadHitKnockbackDistance = 0.24f;
	static inline float kHeadHitTiltAngle = 0.13f;
	static inline float kHeadHitShakeAmplitude = 0.045f;
	static inline float kHeadHitShakeFrequency = 42.0f;
	static inline float kHeadSlamTime = 0.24f;
	static inline float kHeadSlamRecoveryTime = 0.18f;
	static inline float kHeadSlamHopHeight = 0.95f;
	static inline float kHeadSlamKnockbackRadius = 6.0f;
	static inline float kHeadSlamKnockbackSpeed = 42.0f;
	static inline float kHeadSlamKnockbackAngle = 0.22f;
	static inline float kIntroJumpSpinTime = 0.90f;
	static inline float kIntroJumpHeight = 2.4f;
	static inline float kIntroHandsStartTiming = 0.35f;
	bool isHeadSlamImpactRequested_ = false;
	NemoEngine::Vector3 headSlamImpactPosition_{};

	//=============コマの吹き飛びと落下=============
	std::array<KomaState, kMaxKomaCount> komaStates_{};
	std::array<NemoEngine::Vector3, kMaxKomaCount> komaVelocities_{};
	std::array<FallingMotion, kMaxKomaCount> komaFallingMotions_{};
	FallingMotion headFallingMotion_{};
	bool isHeadFalling_ = false;
	NemoEngine::Vector3 arenaCenter_{};
	float arenaRadius_ = 27.4f;
	static inline float kKomaLaunchSpeed = 24.0f;
	static inline float kKomaLaunchGravity = -20.0f;
	static inline float kKomaFallDelay = 0.12f;
	static inline float kKomaFallTime = 0.22f;
	static inline float kHeadFallShakeTiming = 0.80f;
	static inline float kKomaDespawnDistance = 12.0f;
	static inline float kKomaSupportReleaseDistance = kKomaRadius * 2.0f;

	//=============通常移動=============

	enum class MovementType {
		kBounce,
		kCircle,
		kKeepDistance,
		kOrbitPlayer,
	};
	enum class KeepDistancePhase {
		kMove,
		kWait,
	};
	// フェーズごとに異なる移動を割り当て、起動後の戦い方に変化を付ける。
	static inline std::array<MovementType, kMaxHealth> phaseMovementTypes_ = {
		MovementType::kBounce,
		MovementType::kCircle,
		MovementType::kKeepDistance,
		MovementType::kBounce,
	};
	MovementType movementType_ = phaseMovementTypes_[0];
	KeepDistancePhase keepDistancePhase_ = KeepDistancePhase::kMove;
	NemoEngine::Vector3 bounceVelocity_ = { 3.5f, 0.0f, 2.5f };
	NemoEngine::Vector3 keepDistanceTarget_{};
	float circleAngle_ = 0.0f;
	float keepDistanceTimer_ = 0.0f;
	bool isMovementBoundaryVisible_ = true;
	bool isGameOverBehaviorActive_ = false;
	static inline float kMoveSpeed = 3.5f;
	static inline float kFacingFollowSpeed = 5.0f;
	static inline float kBounceMoveRadius = 11.0f;
	static inline NemoEngine::Vector3 kCircleCenter = { 0.0f, 0.0f, 0.0f };
	static inline float kCircleMoveRadius = 8.0f;
	static inline float kCircleAngularSpeed = 0.45f;
	static inline float kKeepDistance = 10.0f;
	static inline float kKeepDistanceWaitTime = 0.80f;
	static inline float kPlayerOrbitDistance = 9.0f;
	static inline float kPlayerOrbitAngularSpeed = 0.75f;
	static inline float kAttackInterval = 1.20f;
	float attackIntervalTimer_ = kAttackInterval;

	//=============仮の球型拳攻撃=============

	enum class FistAttackPhase {
		kInactive,
		kRaise,
		kLockOn,
		kSlam,
		kImpactWait,
		kCooldown,
	};
	enum class RocketPunchPhase {
		kInactive,
		kLower,
		kCharge,
		kLaunch,
		kImpactWait,
		kCooldown,
	};
	enum class ScriptedAttackType {
		kNone,
		kPincer,
		kTripleShockWave,
		kOrbitHands,
		kChaseBlock,
	};
	enum class ScriptedAttackPhase {
		kPrepare,
		kAttack,
		kWait,
		kReturn,
	};

	bool isActive_ = false;
	NemoEngine::Blackboard behaviorBlackboard_;
	NemoEngine::BTComponent behaviorTree_{ &behaviorBlackboard_ };
	FistAttackPhase fistAttackPhase_ = FistAttackPhase::kInactive;
	RocketPunchPhase rocketPunchPhase_ = RocketPunchPhase::kInactive;
	ScriptedAttackType scriptedAttackType_ = ScriptedAttackType::kNone;
	ScriptedAttackPhase scriptedAttackPhase_ = ScriptedAttackPhase::kPrepare;
	std::array<NemoEngine::Transform, kHandCount> scriptedStartTransforms_{};
	NemoEngine::Vector3 scriptedTarget_{};
	NemoEngine::Vector3 scriptedDirection_{};
	float scriptedAttackTimer_ = 0.0f;
	int32_t scriptedCount_ = 0;
	int32_t comboCount_ = 0;
	float komaShotPrepareTimer_ = 0.0f;
	bool isKomaShotPreparing_ = false;
	NemoEngine::Vector3 komaShotTarget_{};
	size_t shotKomaIndex_ = kMaxKomaCount;
	bool isShotKomaReflected_ = false;
	size_t attackingHandIndex_ = 0;
	size_t nextAttackHandIndex_ = 0;
	float fistAttackTimer_ = 0.0f;
	NemoEngine::Vector3 fistStartPosition_{};
	NemoEngine::Vector3 fistSlamTarget_{};
	NemoEngine::Vector3 rocketPunchChargePosition_{};
	NemoEngine::Vector3 rocketPunchTargetPosition_{};
	NemoEngine::Vector3 rocketPunchDirection_{};
	NemoEngine::Vector3 rocketPunchTelegraphPosition_{};
	float attackTelegraphLength_ = 0.0f;
	NemoEngine::Vector3 fistTargetMarkerPosition_{};
	bool isFistTargetMarkerVisible_ = false;
	bool isRocketPunchTelegraphVisible_ = false;
	static inline float kFistRadius = 0.85f;
	static inline float kFistRaiseHeight = 7.0f;
	static inline float kFistRaiseTime = 0.75f;
	static inline float kFistLockOnTime = 0.45f;
	static inline float kFistSlamTime = 0.22f;
	static inline float kFistImpactWaitTime = 0.24f;
	static inline float kFistCooldownTime = 0.65f;
	static inline float kFistShakeAmplitude = 0.12f;
	static inline float kFistShakeFrequency = 32.0f;
	static inline float kHandReturnSpeed = 24.0f;
	static inline float kHandFollowSpeed = 12.0f;
	static inline float kHandRotationSpeed = 16.0f;
	static inline float kHandIdleYawOffset = 0.30f;
	static inline float kHandEntranceTime = 0.85f;
	static inline float kHandEntranceDistance = 9.0f;
	static inline float kHandEntranceHeight = 3.0f;
	static inline float kFistTargetMarkerScale = 2.4f;
	static inline NemoEngine::Vector3 kFistTargetMarkerColor = { 1.0f, 0.2f, 0.2f };
	static inline float kFistTargetMarkerAlpha = 0.85f;
	static inline int32_t kFistDamage = 20;
	static inline float kRocketPunchLowerTime = 0.45f;
	static inline float kRocketPunchChargeTime = 0.45f;
	static inline float kRocketPunchLaunchTime = 0.28f;
	static inline float kRocketPunchImpactWaitTime = 0.30f;
	static inline float kRocketPunchCooldownTime = 0.35f;
	static inline float kRocketPunchBossOffset = 0.60f;
	static inline float kRocketPunchTravelDistance = 16.0f;
	static inline float kRocketPunchChargeShake = 0.10f;
	static inline float kRocketPunchTelegraphWidth = 2.0f;
	static inline NemoEngine::Vector3 kRocketPunchTelegraphColor = { 1.0f, 0.16f, 0.08f };
	static inline float kRocketPunchTelegraphAlpha = 0.85f;
	static constexpr float kRocketPunchTelegraphGroundHeight = 0.015f;

	//=============追加攻撃=============
	static inline float kPatternPrepareTime = 0.55f;
	static inline float kPatternAttackTime = 0.42f;
	static inline float kPatternWaitTime = 0.28f;
	static inline float kPincerDistance = 7.0f;
	static inline float kOrbitHandRadius = 5.0f;
	static inline float kOrbitHandTime = 2.2f;
	static inline float kChaseTime = 1.8f;
	static inline int32_t kAlternatingSlamCount = 3;
	static inline int32_t kDoubleRocketCount = 2;
	static inline float kTripleShockWaveInterval = 0.32f;

	//=============コマ射出=============
	static inline float kKomaShotPrepareTime = 1.80f;
	static inline float kKomaShotSpeed = 18.0f;
	static inline float kKomaReflectSpeed = 42.0f;
	static inline float kKomaReflectCorrectionAngle = 20.0f;
	static inline float kKomaCollisionSplitAngle = 30.0f;
	static inline float kKomaShotTelegraphWidth = 4.0f;
	static inline float kKomaShotBlinkStartSpeed = 2.0f;
	static inline float kKomaShotBlinkEndSpeed = 8.0f;

public:
	//=============頭たたきつけ参照=============
	float GetHeadSlamKnockbackRadius() const { return kHeadSlamKnockbackRadius; }
	float GetHeadSlamKnockbackSpeed() const { return kHeadSlamKnockbackSpeed; }
	float GetHeadSlamKnockbackAngle() const { return kHeadSlamKnockbackAngle; }

};
