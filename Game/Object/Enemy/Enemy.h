#pragma once
#include "../GameObject.h"
#include "Engine/NemoEngine.h"

class Enemy :public GameObject {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override;

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();
private:
	static const inline char* className = "Enemy";

	Model model_;
	Transform transform_ = { .translate{ 0.0f,0.0f,20.0f } };
	static inline float kMoveSpeed = 3.0f;
	Vector3 velocity_ = {0.0f,0.0f,-kMoveSpeed };
};

