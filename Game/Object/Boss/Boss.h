#pragma once
#include "Game/Object/Character/BaseCharacter.h"
#include "Game/Collision/Collider.h"
#include "Engine/NemoEngine.h"
#include "Engine/AI/BehaviorTree/BehaviorTree.h"
#include <array>

// 現段階では「積まれた見た目」を担当するボス本体。
// コマのHP・吹き飛び・落下状態は、ここへ後から追加していく。
class Boss : public BaseCharacter {
public:
	//=============基本処理=============
	void Initialize(const std::map<std::string, NemoEngine::Model*>& models) override;
	void Update() override;
	void Draw() override;
	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();
	void StartKomaSpawn();
	void SetStackedState();
	void SetDisplayTransform(const NemoEngine::Transform& transform) { displayTransform_ = transform; }
	void SetPlayerTransform(const NemoEngine::Transform* transform) { playerTransform_ = transform; }
	bool ConsumeKomaSpawnImpact();
	bool ConsumeHeadFallImpact();
	bool ConsumeAttackHit();
	bool ConsumeKomaHitEffect(NemoEngine::Vector3& position, NemoEngine::Vector3& direction);
	bool HitKoma(const Collider* collider, const NemoEngine::Vector3& direction, const NemoEngine::Vector3& contactPoint);
	bool HitByAttack(const NemoEngine::CollisionInfo& collisionInfo, const NemoEngine::Vector3& direction);
	void SetArenaBoundary(const NemoEngine::Vector3& center, float radius);

	//=============参照取得=============
	std::array<Collider*, 3> GetKomaColliders();
	Collider* GetHeadCollider() { return &headCollider_; }
	Collider* GetBlockingCollider() { return &blockingCollider_; }
	Collider* GetFistCollider() { return &fistCollider_; }
	int32_t GetFistDamage() const { return kFistDamage; }
	bool ConsumeShockWaveRequest(NemoEngine::Vector3& position);
	std::array<const NemoEngine::Transform*, 2> GetLockOnTargets() const;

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
	void UpdateFallingKoma(size_t index);
	void UpdateFallingHead();
	size_t GetLowestStackedKomaIndex() const;
	void ConfigureBlockingCollider();
	void EnableStackColliders(bool enabled);
	void BeginFistRaise();
	NemoEngine::NodeState UpdateFistAttack();
	void StopFistAttack();
	void UpdateFistCollider();
	void DrawFistTargetMarker();
	NemoEngine::Transform MakeDisplayTransform(const NemoEngine::Transform& transform) const;
	void ImGuiSetting();

	//=============モデル寸法=============
	static const inline char* className = "Boss";
	static constexpr size_t kKomaCount = 3;
	// OBJを確認した実寸。通常コマは原点中心、頭コマは下端が原点から -0.525 の位置
	static constexpr float kKomaHeight = 1.075f;
	static constexpr float kKomaHalfHeight = kKomaHeight * 0.5f;
	static constexpr float kHeadBottomFromOrigin = 0.525f;
	static constexpr float kHeadHalfHeight = 1.558f;
	static constexpr float kHeadCenterFromOrigin = 1.033f;

	//=============モデルと当たり判定=============
	static constexpr const char* kKomaModelName = "Koma";
	static constexpr const char* kKomaHeadModelName = "KomaHead";
	static constexpr const char* kBehaviorTreeFilePath = "resources/AIAssets/Boss.json";
	std::array<NemoEngine::Transform, kKomaCount> komaTransforms_;
	NemoEngine::Transform headTransform_;
	NemoEngine::Transform displayTransform_;
	std::array<Collider, kKomaCount> komaColliders_;
	Collider headCollider_;
	Collider blockingCollider_;
	Collider fistCollider_;
	NemoEngine::Model fistModel_;
	NemoEngine::Transform fistTransform_;
	NemoEngine::Sprite fistTargetMarkerSprite_;
	const NemoEngine::Transform* playerTransform_ = nullptr;

	//=============出現演出の状態=============
	SpawnPhase spawnPhase_ = SpawnPhase::kHeadOnly;
	std::array<bool, kKomaCount> isKomaVisible_{};
	std::array<NemoEngine::Vector3, kKomaCount> komaStartPositions_{};
	NemoEngine::Vector3 headStartPosition_{};
	size_t spawnedKomaCount_ = 0;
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

	//=============コマの吹き飛びと落下=============
	std::array<KomaState, kKomaCount> komaStates_{};
	std::array<NemoEngine::Vector3, kKomaCount> komaVelocities_{};
	std::array<FallingMotion, kKomaCount> komaFallingMotions_{};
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

	//=============仮の球型拳攻撃=============

	enum class FistAttackPhase {
		kInactive,
		kRaise,
		kSlam,
		kCooldown,
	};

	bool isActive_ = false;
	NemoEngine::Blackboard behaviorBlackboard_;
	NemoEngine::BTComponent behaviorTree_{ &behaviorBlackboard_ };
	FistAttackPhase fistAttackPhase_ = FistAttackPhase::kInactive;
	float fistAttackTimer_ = 0.0f;
	NemoEngine::Vector3 fistStartPosition_{};
	NemoEngine::Vector3 fistSlamTarget_{};
	NemoEngine::Vector3 fistTargetMarkerPosition_{};
	bool isFistTargetMarkerVisible_ = false;
	static inline float kFistRadius = 0.85f;
	static inline float kFistRaiseHeight = 7.0f;
	static inline float kFistRaiseTime = 0.75f;
	static inline float kFistSlamTime = 0.22f;
	static inline float kFistCooldownTime = 0.65f;
	static inline float kFistShakeAmplitude = 0.12f;
	static inline float kFistShakeFrequency = 32.0f;
	static inline float kFistTargetMarkerScale = 2.4f;
	static inline NemoEngine::Vector3 kFistTargetMarkerColor = { 1.0f, 0.2f, 0.2f };
	static inline float kFistTargetMarkerAlpha = 0.85f;
	static inline int32_t kFistDamage = 20;

};
