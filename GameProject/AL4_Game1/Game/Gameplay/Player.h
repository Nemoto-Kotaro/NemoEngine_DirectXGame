#pragma once

#include "Character.h"
#include <NemoEngine/NemoEngine.h>

class BaseEnemy;

// 前方宣言
class MapChipField;
struct IndexSet;

struct CollisionMapInfo {
	bool isCeilingHit = false;
	bool isGroundHit = false;
	bool isWallHit = false;
	NemoEngine::Vector3 MoveOffset;
};

enum Corner {
	kRightBottom,
	kLeftBottom,
	kRightTop,
	kLeftTop,

	kNumCorner
};

class Player {
public:
	enum class RectSide {
		kTop,
		kBottom,
		kRight,
		kLeft,

		kDirCount
	};

	enum class Behavior { kRoot, kAttack, kUnknown, kKnockback };

	enum class AttackPhase { kCharge, kDash, kRecovery };
	enum class KnockbackPhase { kKnockback, kDown };

private:



	NemoEngine::Model* model_ = nullptr;
	NemoEngine::Transform worldTransform_;

	NemoEngine::Vector3 rotation_{};
	// カメラ
	

	MapChipField* mapChipField_ = nullptr;

	// デスフラグ
	bool isDead_ = false;
	bool isScrollPushDead_ = false;

	
	// スクロールで死んだときのデス演出
	float deathCounter_ = 0.0f;
	static inline float deathDuration_ = 1.0f;
	static inline float deathVanishDuration_ = 3.0f;
	float deathDirectionStrat = 0.0f;
	float deathDirectionEnd = 0.0f;

	// 当たり判定
	static inline float kWidth = 0.8f;
	static inline float kHeight = 0.8f;
	static inline float kBlank = 0.00001f;

	// 振るまい
	Behavior behavior_ = Behavior::kRoot;
	Behavior behaviorRequest_ = Behavior::kUnknown;

	// 移動
	static inline float kAcceleration = 0.006f;
	static inline float kAttenuation = 0.07f;
	static inline float kLimitRunSpeed = 0.3f;
	NemoEngine::Vector3 velocity_ = {};
	NemoEngine::Vector3 lerpStrat_ = {};

	// 回転
	LRDirection lrDirection_ = LRDirection::kRight;
	float turnFirstRotationY_ = 0.0f;
	float turnTimer_ = 0.0f;

	static inline float kTimerTurn = 0.3f;

	// ジャンプ
	bool onGround_ = true;
	static inline float kGravityAcceleration = 0.025f;
	static inline float kLimitFallSpeed = 0.4f;
	static inline float kJumpAcceleration = 0.40f;

	// 地形ヒットの減衰
	static inline float kAttenuationLanding = 0.03f;
	static inline float kAttenuationWall = 0.03f;

	// 攻撃行動
	AttackPhase attackPhase_;
	float attackCounter_ = 0.0f;

	// 攻撃の動作時間
	static inline float attackChargeDuration = 0.02f;
	static inline float attackDashDuration = 0.3f;
	static inline float attackRecoveryDuration = 0.04f;

	// ノックバック
	bool isRequestKnockback_ = false;

	KnockbackPhase knockbackPhase_;
	float knockbackCounter_ = 0.0f;

	// ノックバックの動作時間
	static inline float knockbackDuration = 0.1f;
	static inline float knockbackDownDuration = 0.05f;

	// 吹き飛ぶ勢い
	static inline float knockbackPower = -0.45f;

	// 攻撃エフェクト
	NemoEngine::Model* modelAttack_ = nullptr;
	NemoEngine::Transform worldTransformAttack_;
	

	NemoEngine::Vector3 kAttackVelocity = {0.35f, 0.0f, 0.0f};

	NemoEngine::Vector3 CornerPosition(const NemoEngine::Vector3& position, Corner corner);

	void BehaviorRootInitialize();
	void BehaviorRootUpdate();

	void BehaviorAttackInitialize();
	void BehaviorAttackUpdate();

	void BehaviorKnockbackInitialize();
	void BehaviorKnockbackUpdate();

	void MoveInPut();
	void MapCollision(CollisionMapInfo& info);
	void MapCollisionTop(CollisionMapInfo& info);
	void MapCollisionBottom(CollisionMapInfo& info);
	void MapCollisionRight(CollisionMapInfo& info);
	void MapCollisionLeft(CollisionMapInfo& info);

	bool IsMapBlockEdgeHit(CollisionMapInfo& info, RectSide dir, IndexSet& indexSet);

	void IsHitCeiling(const CollisionMapInfo& info);
	void IsHitGround(const CollisionMapInfo& info);
	void IsHitWall(const CollisionMapInfo& info);

public:
	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

	void Initialize(NemoEngine::Model* model, NemoEngine::Model* modelAttack, const NemoEngine::Vector3& position);
	void Update();
	void UpdateMatrix();
	void Draw();

	void OnCollision(const BaseEnemy* enemy);
	//スクロールの押出
	void ScrollPush(const NemoEngine::Vector3& cameraTrans, float halfWidth);

	// ゲッタセッタ系
	NemoEngine::Vector3 GetWorldPosition() const;
	NemoEngine::AABB GetAABB();

	LRDirection GetLRDirection() const { return lrDirection_; };

	void SetMapChipField(MapChipField* mapChipField) { mapChipField_ = mapChipField; };
	NemoEngine::Transform& GetWorldTransform() { return worldTransform_; };
	const NemoEngine::Vector3& GetVelocity() const { return velocity_; };
	bool IsDead() const { return isDead_; };
	bool IsAttack() const;
	bool IsKnockback() const;

	void RequestKnockback() { isRequestKnockback_ = true; };
};
