#pragma once
#include "Engine/NemoEngine.h"
class LockOn;

//追従カメラのクラス
class FollowCamera :public Camera {
public:
	void Initialize(float windowWidth, float windowHeight) override;
	void Update() override;
	void PostUpdate() override;

private:
	Transform GetTargetTransform() const;
	void ImGuiSetting();
	void UpdateLocked();
	void UpdateFree();

private:
	const Transform* target_ = nullptr;
	static inline float kRotateSpeed = 1.0f;
	static inline Vector3 offset_ = { 0.0f,1.0f,-6.0f };

	float yaw_;
	float pitch_;

	const LockOn* lockOn_ = nullptr;

public:
	const Transform& GetTransform() const { return transform_; };
	void SetTarget(const Transform* target) { target_ = target; };
	void SetLockOn(const LockOn* lockOn) { lockOn_ = lockOn; };
};

