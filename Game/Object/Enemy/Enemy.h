#pragma once
#include "../GameObject.h"
#include "Engine/NemoEngine.h"

class Enemy :public GameObject {
public:
	enum class Phase {
		Approach,
		Leave
	};

	void Initialize() override;
	void Update() override;
	void Draw() override;

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();
private:
	void ApproachUpdate();
	void LeaveUpdate();

private:
	static const inline char* className = "Enemy";

	Model model_;
	Transform transform_ = { .translate{ 0.0f,0.0f,20.0f } };
	Phase phase_ = Phase::Approach;

	//Approach
	static inline Vector3 approachVelocity_ = { 0.0f,0.0f,-3.0f };

	//Leave
	static inline Vector3 leaveVelocity_ = { -3.0f,5.0f, 1.0f };

};

