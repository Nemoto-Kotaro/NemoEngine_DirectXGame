#pragma once
#include "Game/Object/Character/BaseCharacter.h"
#include "Game/Collision/Collider.h"
#include "Engine/NemoEngine.h"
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
	bool ConsumeKomaSpawnImpact();
	bool ConsumeHeadFallImpact();
	bool HitKoma(const Collider* collider, const NemoEngine::Vector3& direction);
	bool HitByAttack(const Collider* collider, const NemoEngine::Vector3& direction);
	void SetArenaBoundary(const NemoEngine::Vector3& center, float radius);

	//=============参照取得=============
	std::array<Collider*, 3> GetKomaColliders();
	Collider* GetHeadCollider() { return &headCollider_; }
	Collider* GetBlockingCollider() { return &blockingCollider_; }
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
	std::array<NemoEngine::Transform, kKomaCount> komaTransforms_;
	NemoEngine::Transform headTransform_;
	std::array<Collider, kKomaCount> komaColliders_;
	Collider headCollider_;
	Collider blockingCollider_;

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
};
