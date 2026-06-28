#pragma once
#include "Engine/NemoEngine.h"

class FollowCamera :public Camera {
public:
	void Initialize(float windowWidth, float windowHeight) override;
	void Update() override;
	void PostUpdate() override;


private:
	const Transform* target_ = nullptr;
	static inline float kRotateSpeed = 1.0f;
	static inline Vector3 offset_ = { 0.0f,1.0f,-6.0f };

	float yaw_;
	float pitch_;

public:
	const Transform& GetTransform() const { return transform_; };
	void SetTarget(const Transform* target) { target_ = target; };
};

