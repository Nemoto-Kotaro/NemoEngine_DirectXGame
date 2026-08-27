#pragma once
#include "Engine/NemoEngine.h"
#include <vector>

//=============ロックオン候補=============
struct LockOnTarget {
	const NemoEngine::Transform* transform = nullptr;
	float radius = 0.0f;
};

class LockOn {
public:
	void Initialize();
	void Update(const NemoEngine::Camera& camera);
	void SetTargets(const std::vector<LockOnTarget>& targets);
	void LockTarget(const NemoEngine::Transform* target);
	void Unlock();

	bool ExistTarget() const;
	NemoEngine::Vector3 GetTargetPosition() const;
	float GetTargetRadius() const;

private:
	void UpdateLocked(const NemoEngine::Camera& camera);
	int32_t FindTarget(const NemoEngine::Camera& camera) const;
	int32_t FindSwapTarget(const NemoEngine::Camera& camera, const NemoEngine::Vector2& inputDirection) const;
	bool IsTargetInView(const NemoEngine::Vector3& positionView) const;

	static inline float kMinDistance_ = 0.0f;
	static inline float kMaxDistance_ = 30.0f;
	static inline float kAngleRangeDeg_ = 20.0f;
	static inline float kSwapInputThreshold_ = 0.75f;
	static inline float kSwapInputReleaseThreshold_ = 0.25f;

	std::vector<LockOnTarget> targets_;
	int32_t targetIndex_ = -1;
	bool isSwapInputReady_ = true;
};
