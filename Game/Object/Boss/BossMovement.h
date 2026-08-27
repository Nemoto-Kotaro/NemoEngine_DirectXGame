#pragma once
#include "Engine/Math/Vector/Vector.h"
#include <array>
#include <cstdint>

class BossMovement {
public:
	//=============移動種類=============
	enum class Type {
		kBounce,
		kCircle,
		kKeepDistance,
		kOrbitPlayer,
	};

	static constexpr size_t kPhaseCount = 4;

	//=============基本処理=============
	NemoEngine::Vector3 Update(
		const NemoEngine::Vector3& currentPosition,
		const NemoEngine::Vector3* playerPosition,
		const NemoEngine::Vector3& arenaCenter,
		float arenaRadius,
		float bodyRadius,
		int32_t phaseIndex,
		float deltaTime);

	void Reset(
		const NemoEngine::Vector3& currentPosition,
		const NemoEngine::Vector3* playerPosition,
		const NemoEngine::Vector3& arenaCenter);

	void DrawBoundary(const NemoEngine::Vector3& arenaCenter, float arenaRadius, float bodyRadius) const;
	void ImGuiSetting(const char* groupName, int32_t phaseIndex);

	//=============調整値=============
	static void RegisterGlobalVariables(const char* groupName);
	static void ApplyGlobalVariables(const char* groupName);

private:
	//=============距離維持の状態=============
	enum class KeepDistancePhase {
		kMove,
		kWait,
	};

	NemoEngine::Vector3 UpdateBounce(
		const NemoEngine::Vector3& currentPosition,
		const NemoEngine::Vector3& arenaCenter,
		float movementRadius,
		float deltaTime);

	NemoEngine::Vector3 UpdateCircle(
		const NemoEngine::Vector3& currentPosition,
		float arenaRadius,
		float bodyRadius,
		float deltaTime);

	NemoEngine::Vector3 UpdateKeepDistance(
		const NemoEngine::Vector3& currentPosition,
		const NemoEngine::Vector3& playerPosition,
		const NemoEngine::Vector3& arenaCenter,
		float movementRadius,
		float deltaTime);

	NemoEngine::Vector3 UpdatePlayerOrbit(
		const NemoEngine::Vector3& currentPosition,
		const NemoEngine::Vector3& playerPosition,
		const NemoEngine::Vector3& arenaCenter,
		float arenaRadius,
		float bodyRadius,
		float deltaTime);

	float GetMovementRadius(float arenaRadius, float bodyRadius) const;

	//=============移動状態=============
	static inline std::array<Type, kPhaseCount> phaseTypes_ = {
		Type::kBounce,
		Type::kCircle,
		Type::kKeepDistance,
		Type::kBounce,
	};

	Type currentType_ = phaseTypes_[0];
	KeepDistancePhase keepDistancePhase_ = KeepDistancePhase::kMove;
	NemoEngine::Vector3 bounceVelocity_ = { 3.5f, 0.0f, 2.5f };
	NemoEngine::Vector3 keepDistanceTarget_{};
	float circleAngle_ = 0.0f;
	float keepDistanceTimer_ = 0.0f;
	bool isBoundaryVisible_ = true;

	static inline float moveSpeed_ = 3.5f;
	static inline float bounceRadius_ = 11.0f;
	static inline float bounceRandomAngle_ = 20.0f;
	static inline NemoEngine::Vector3 circleCenter_ = { 0.0f, 0.0f, 0.0f };
	static inline float circleRadius_ = 8.0f;
	static inline float circleAngularSpeed_ = 0.45f;
	static inline float keepDistance_ = 10.0f;
	static inline float keepDistanceMoveSpeed_ = 3.5f;
	static inline float keepDistanceWaitTime_ = 0.80f;
	static inline float playerOrbitDistance_ = 9.0f;
	static inline float playerOrbitAngularSpeed_ = 0.75f;
};
