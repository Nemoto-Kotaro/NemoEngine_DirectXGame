#pragma once
#include "Engine/NemoEngine.h"
#include "../../Object/Enemy/Enemy.h"
#include "../../Object/Player/Player.h"
#include <list>
#include <memory>
#include <utility>

class LockOn {
public:
	void Initialize();
	void Update(std::list<std::unique_ptr<Enemy>>& enemies, const NemoEngine::Camera& camera);


	Enemy* GetTarget_() const { return target_; };
	bool ExistTarget() const { return target_ != nullptr; };
	NemoEngine::Vector3 GetTargetPosition() const;

private:
	bool IsTargetInView(const NemoEngine::Vector3& enemyWorld, const NemoEngine::Vector3& positionView);
	Enemy* FindTarget(std::list<std::unique_ptr<Enemy>>& enemies, const NemoEngine::Camera& camera);

	void UpdateLocked(const NemoEngine::Camera& camera);
	void UpdateUnLocked(std::list<std::unique_ptr<Enemy>>& enemies, const NemoEngine::Camera& camera);

private:
	Enemy* target_ = nullptr;


	static inline float kMinDistance = 0.0f;
	static inline float kMaxDistance = 30.0f;
	static inline float kAngleRangeDeg_ = 20.0f;
};
