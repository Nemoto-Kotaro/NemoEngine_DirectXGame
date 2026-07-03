#pragma once
#include "../GameObject.h"
#include "Engine/NemoEngine.h"
#include "../Player/PlayerContext.h"
#include "Game/Collision/Collider.h"
#include "EnemyState.h"
#include "../../Utility/TimedCall.h"
#include <optional>

class BulletManager;

class Enemy :public GameObject {
public:

	void Initialize(BulletManager* bulletManger, Transform* parent);
	void Update() override;
	void PostUpdate() override;
	void Draw() override;
	void OnCollision() override;

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

public:
	void Shot();
	void Fire();
	void ShotCallClear() { timedCalls_.clear(); };
	void ChangeStateRequest(std::unique_ptr<BaseEnemyState> state);

private:
	BulletManager* bulletManger_ = nullptr;
	void ChangeState(std::unique_ptr<BaseEnemyState> state);

private:


	static const inline char* className = "Enemy";


	Transform localTransform_;
	Hierarchy parent_;

	Model model_;

	std::unique_ptr<BaseEnemyState> state_;
	std::unique_ptr<BaseEnemyState> nextState_;

	PlayerContextData playerData_;
	static inline float kColliderRadius = 0.5f;

	Collider collider_;
	bool isDead_ = false;

	//=======弾の発射=======
	static inline float kFireInterval = 1.0f;
	float fireTimer_ = 0.0f;

	std::list<std::unique_ptr<TimedCall>> timedCalls_;
	std::vector<std::unique_ptr<TimedCall>> shotPending_;

	static inline float kBulletSpeed = 10.0f;
	Vector3 bulletVelocity_ = { 0.0f,0.0f,kBulletSpeed };

public:
	void SetLocalTranslate(const Vector3& translate) { localTransform_.translate = translate; };
	const Vector3& GetLocalTranslate()const { return localTransform_.translate; };

	void SetPlayerData(const PlayerContextData& playerData) { playerData_ = playerData; };
	Collider* GetColliderPtr() { return &collider_; };
	bool IsDead() const { return isDead_; };
};
