#pragma once
#include "../GameObject.h"
#include "Engine/NemoEngine.h"
#include "../Player/PlayerContext.h"
#include "Game/Collision/Collider.h"

class BulletManager;

class Enemy :public GameObject {
public:
	enum class Phase {
		Approach,
		Leave
	};

	void Initialize(BulletManager* bulletManger, Transform* parent);
	void Update() override;
	void PostUpdate() override;
	void Draw() override;
	void OnCollision() override;

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

	static void(Enemy::*spFuncTable[])();
private:
	void ApproachUpdate();
	void LeaveUpdate();
	void Shot();
private:
	BulletManager* bulletManger_ = nullptr;

private:


	static const inline char* className = "Enemy";


	Transform localTransform_;
	Hierarchy parent_;

	Model model_;
	Phase phase_ = Phase::Approach;

	PlayerContextData playerData_;
	static inline float kColliderRadius = 0.5f;

	Collider collider_;
	bool isDead_ = false;

	//Approach
	static inline Vector3 approachVelocity_ = { 0.0f,0.0f,-3.0f };

	//Leave
	static inline float kLeaveLineZ_ = 11.0f;
	static inline Vector3 leaveVelocity_ = { -3.0f,5.0f, 1.0f };

	//=======弾の発射=======
	static inline float kFireInterval = 1.0f;
	float fireTimer_ = 0.0f;

	static inline float kBulletSpeed = 10.0f;
	Vector3 bulletVelocity_ = { 0.0f,0.0f,kBulletSpeed };

public:
	void SetTranslate(const Vector3& translate) { localTransform_.translate = translate; };

	void SetPlayerData(const PlayerContextData& playerData) { playerData_ = playerData; };
	Collider* GetColliderPtr() { return &collider_; };
	bool IsDead() const { return isDead_; };
};