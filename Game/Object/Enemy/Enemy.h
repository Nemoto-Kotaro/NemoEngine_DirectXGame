#pragma once
#include "../GameObject.h"
#include "Engine/NemoEngine.h"
#include "../Player/PlayerContext.h"

class BulletManager;

class Enemy :public GameObject {
public:
	enum class Phase {
		Approach,
		Leave
	};

	void Initialize(BulletManager* bulletManger);
	void Update() override;
	void Draw() override;

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();
private:
	void ApproachUpdate();
	void LeaveUpdate();
	void Shot();

private:
	BulletManager* bulletManger_ = nullptr;

private:


	static const inline char* className = "Enemy";

	Model model_;
	Transform transform_ = { .translate{ 0.0f,0.0f,20.0f } };
	Phase phase_ = Phase::Approach;

	PlayerContextData playerData_;

	//Approach
	static inline Vector3 approachVelocity_ = { 0.0f,0.0f,-3.0f };

	//Leave
	static inline float kLeaveLineZ_ = 1.0f;
	static inline Vector3 leaveVelocity_ = { -3.0f,5.0f, 1.0f };

	//=======弾の発射=======
	static inline float kFireInterval = 1.0f;
	float fireTimer_ = 0.0f;

	static inline float kBulletSpeed = 7.0f;
	Vector3 bulletVelocity_ = { 0.0f,0.0f,kBulletSpeed };

public:
	void SetPlayerData(const PlayerContextData& playerData) { playerData_ = playerData; };
};

