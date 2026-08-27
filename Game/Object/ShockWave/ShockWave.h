#pragma once
#include "Game/Object/GameObject.h"
#include "Game/Collision/Collider.h"
#include "Engine/NemoEngine.h"
#include <unordered_map>
#include <unordered_set>

//=============地面を広がる衝撃波=============
// Bossなどの発生元から切り離した、独立して更新される攻撃オブジェクト。
class ShockWave : public GameObject {
public:
	//=============基本処理=============
	void Initialize(const NemoEngine::Model& model, const NemoEngine::Vector3& position);
	void Update() override;
	void Draw() override;

	//=============設定と参照=============
	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();
	static void ImGuiSetting();
	Collider* GetCollider() { return &collider_; }
	int32_t GetDamage() const { return kDamage; }
	bool IsFinished() const { return isFinished_; }
	// 波の中心線が対象を通過したフレームだけ true を返す。
	// 対象側・波側のどちらが動いても、内側／外側の両方から判定できる。
	bool CheckPassHit(const GameObject* target, const NemoEngine::Vector3& targetPosition, bool isGrounded);

private:
	//=============見た目と当たり判定=============
	static constexpr const char* className = "ShockWave";
	NemoEngine::Model model_;
	NemoEngine::Transform visualTransform_;
	Collider collider_;
	std::unordered_set<const GameObject*> hitTargets_;
	std::unordered_map<const GameObject*, float> previousTargetDistances_;
	float elapsedTime_ = 0.0f;
	float previousRingRadius_ = 0.0f;
	float currentRingRadius_ = 0.0f;
	bool isFinished_ = false;

	//=============調整値=============
	static inline float kStartRadius = 0.7f;
	static inline float kMaxRadius = 11.0f;
	static inline float kThickness = 0.75f;
	static inline float kDuration = 0.65f;
	static inline float kFadeStart = 0.62f;
	static inline float kVisualHeight = 0.16f;
	static inline float kColliderHalfHeight = 0.12f;
	static inline int32_t kDamage = 15;
	static inline NemoEngine::Vector3 kColor = { 1.0f, 0.55f, 0.12f };
};
