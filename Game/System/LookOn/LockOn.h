#pragma once
#include "Engine/NemoEngine.h"
#include "../../Object/Enemy/Enemy.h"
#include <list>
#include <memory>
#include <utility>

class LockOn {
public:
	void Initialize();
	void Update(std::list<std::unique_ptr<Enemy>>& enemies, const NemoEngine::Camera& camera, const NemoEngine::Vector3& playerPosition);


	Enemy* GetTarget_() const { return target_; };
	bool ExistTarget() const { return target_ != nullptr; };
	NemoEngine::Vector3 GetTargetPosition() const;

private:
	bool IsTargetInView(const NemoEngine::Vector3& enemyWorld, const NemoEngine::Vector3& positionView);
	Enemy* FindTarget(std::list<std::unique_ptr<Enemy>>& enemies, const NemoEngine::Camera& camera);
	Enemy* FindSwapTarget(const std::list<std::unique_ptr<Enemy>>& enemies, const NemoEngine::Vector3& playerPosition, const NemoEngine::Vector2& inputDirection) const;
	float GetSwapTargetAngle(const NemoEngine::Vector3& playerPosition, const NemoEngine::Vector3& candidatePosition) const;

	void UpdateLocked(const std::list<std::unique_ptr<Enemy>>& enemies, const NemoEngine::Vector3& playerPosition);
	void UpdateUnLocked(std::list<std::unique_ptr<Enemy>>& enemies, const NemoEngine::Camera& camera);

private:
	Enemy* target_ = nullptr;


	static inline float kMinDistance = 0.0f;
	static inline float kMaxDistance = 30.0f;
	static inline float kAngleRangeDeg_ = 20.0f;

	static inline float kSwapInputThreshold_ = 0.75f;
	static inline float kSwapInputReleaseThreshold_ = 0.25f;
	static inline float kSwapAngleToleranceDeg_ = 15.0f;
	bool isSwapInputReady_ = true;
};
