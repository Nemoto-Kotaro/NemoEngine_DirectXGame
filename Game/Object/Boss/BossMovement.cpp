#include "BossMovement.h"
#include "Engine/NemoEngine.h"
#include "Engine/Core/Random/Random.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

using namespace NemoEngine;

Vector3 BossMovement::Update(
	const Vector3& currentPosition,
	const Vector3* playerPosition,
	const Vector3& arenaCenter,
	float arenaRadius,
	float bodyRadius,
	int32_t phaseIndex,
	float deltaTime) {
	if (!playerPosition || arenaRadius <= 0.0f) {
		return {};
	}

	const size_t index = (std::min)(static_cast<size_t>((std::max)(phaseIndex, 0)), phaseTypes_.size() - 1);
	const Type phaseType = phaseTypes_[index];
	if (currentType_ != phaseType) {
		currentType_ = phaseType;
		Reset(currentPosition, playerPosition, arenaCenter);
	}

	const float movementRadius = GetMovementRadius(arenaRadius, bodyRadius);
	switch (currentType_) {
	case Type::kBounce:
		return UpdateBounce(currentPosition, arenaCenter, movementRadius, deltaTime);
	case Type::kCircle:
		return UpdateCircle(currentPosition, arenaRadius, bodyRadius, deltaTime);
	case Type::kKeepDistance:
		return UpdateKeepDistance(currentPosition, *playerPosition, arenaCenter, movementRadius, deltaTime);
	case Type::kOrbitPlayer:
		return UpdatePlayerOrbit(currentPosition, *playerPosition, arenaCenter, arenaRadius, bodyRadius, deltaTime);
	}

	return {};
}

void BossMovement::Reset(const Vector3& currentPosition, const Vector3* playerPosition, const Vector3& arenaCenter) {
	Vector3 offset = currentPosition - arenaCenter;
	offset.y = 0.0f;
	if (Vector3Math::LengthSq(offset) > 0.0001f) {
		circleAngle_ = std::atan2(offset.z, offset.x);
	}

	Vector3 centerDirection = arenaCenter - currentPosition;
	centerDirection.y = 0.0f;
	centerDirection = Vector3Math::NormalizeWithFallback(centerDirection, { 0.0f, 0.0f, -1.0f });
	const float startAngle = RandomGenerator::Range(-bounceRandomAngle_, bounceRandomAngle_) * std::numbers::pi_v<float> / 180.0f;
	bounceVelocity_ = QuaternionMath::RotateVector(
		QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, startAngle), centerDirection) * moveSpeed_;

	keepDistancePhase_ = KeepDistancePhase::kMove;
	keepDistanceTimer_ = 0.0f;
	if (playerPosition) {
		Vector3 direction = currentPosition - *playerPosition;
		direction.y = 0.0f;
		direction = Vector3Math::NormalizeWithFallback(direction, { 0.0f, 0.0f, 1.0f });
		keepDistanceTarget_ = *playerPosition + direction * keepDistance_;
		keepDistanceTarget_.y = currentPosition.y;
	}

}

Vector3 BossMovement::UpdateBounce(const Vector3& currentPosition, const Vector3& arenaCenter, float movementRadius, float deltaTime) {
	Vector3 nextPosition = currentPosition + bounceVelocity_ * deltaTime;
	Vector3 offset = nextPosition - arenaCenter;
	offset.y = 0.0f;
	const float offsetLength = Vector3Math::Length(offset);
	if (offsetLength > movementRadius && offsetLength > 0.0001f) {
		const Vector3 normal = offset / offsetLength;
		const Vector3 reflectedVelocity = Vector3Math::Reflect(bounceVelocity_, normal);
		const float randomAngle = RandomGenerator::Range(-bounceRandomAngle_, bounceRandomAngle_) * std::numbers::pi_v<float> / 180.0f;
		const float cosine = std::cos(randomAngle);
		const float sine = std::sin(randomAngle);
		const Vector3 randomizedVelocity = {
			reflectedVelocity.x * cosine - reflectedVelocity.z * sine,
			0.0f,
			reflectedVelocity.x * sine + reflectedVelocity.z * cosine,
		};
		bounceVelocity_ = Vector3Math::Dot(randomizedVelocity, normal) < 0.0f ? randomizedVelocity : reflectedVelocity;
		nextPosition = arenaCenter + normal * movementRadius;
		nextPosition.y = currentPosition.y;
	}

	return nextPosition - currentPosition;
}

Vector3 BossMovement::UpdateCircle(const Vector3& currentPosition, float arenaRadius, float bodyRadius, float deltaTime) {
	circleAngle_ += circleAngularSpeed_ * deltaTime;
	const float movementRadius = (std::max)(0.0f, (std::min)(circleRadius_, arenaRadius - bodyRadius));
	Vector3 targetPosition = circleCenter_ + Vector3{ std::cos(circleAngle_) * movementRadius, 0.0f, std::sin(circleAngle_) * movementRadius };
	targetPosition.y = currentPosition.y;

	Vector3 toTarget = targetPosition - currentPosition;
	toTarget.y = 0.0f;
	const float distance = Vector3Math::Length(toTarget);
	if (distance <= 0.0001f) {
		return {};
	}

	const float moveDistance = moveSpeed_ * deltaTime;
	return toTarget * (std::min)(1.0f, moveDistance / distance);
}

Vector3 BossMovement::UpdateKeepDistance(
	const Vector3& currentPosition,
	const Vector3& playerPosition,
	const Vector3& arenaCenter,
	float movementRadius,
	float deltaTime) {
	if (keepDistancePhase_ == KeepDistancePhase::kWait) {
		keepDistanceTimer_ += deltaTime;
		if (keepDistanceTimer_ < keepDistanceWaitTime_) {
			return {};
		}

		keepDistancePhase_ = KeepDistancePhase::kMove;
		Vector3 direction = currentPosition - playerPosition;
		direction.y = 0.0f;
		direction = Vector3Math::NormalizeWithFallback(direction, { 0.0f, 0.0f, 1.0f });
		keepDistanceTarget_ = playerPosition + direction * keepDistance_;

		Vector3 targetOffset = keepDistanceTarget_ - arenaCenter;
		targetOffset.y = 0.0f;
		if (Vector3Math::Length(targetOffset) > movementRadius && movementRadius > 0.0f) {
			keepDistanceTarget_ = arenaCenter + Vector3Math::Normalize(targetOffset) * movementRadius;
		}

		keepDistanceTarget_.y = currentPosition.y;
	}

	Vector3 toTarget = keepDistanceTarget_ - currentPosition;
	toTarget.y = 0.0f;
	const float distance = Vector3Math::Length(toTarget);
	const float moveDistance = keepDistanceMoveSpeed_ * deltaTime;
	if (distance > moveDistance && distance > 0.0001f) {
		return toTarget * (moveDistance / distance);
	}

	keepDistancePhase_ = KeepDistancePhase::kWait;
	keepDistanceTimer_ = 0.0f;
	return distance > 0.0001f ? toTarget : Vector3{};
}

Vector3 BossMovement::UpdatePlayerOrbit(
	const Vector3& currentPosition,
	const Vector3& playerPosition,
	const Vector3& arenaCenter,
	float arenaRadius,
	float bodyRadius,
	float deltaTime) {
	circleAngle_ += playerOrbitAngularSpeed_ * deltaTime;
	Vector3 targetPosition = playerPosition + Vector3{
		std::cos(circleAngle_) * playerOrbitDistance_,
		0.0f,
		std::sin(circleAngle_) * playerOrbitDistance_,
	};

	Vector3 arenaOffset = targetPosition - arenaCenter;
	arenaOffset.y = 0.0f;
	const float movementRadius = (std::max)(0.0f, arenaRadius - bodyRadius);
	const float arenaDistance = Vector3Math::Length(arenaOffset);
	if (arenaDistance > movementRadius && arenaDistance > 0.0001f) {
		targetPosition = arenaCenter + arenaOffset * (movementRadius / arenaDistance);
	}

	targetPosition.y = currentPosition.y;
	Vector3 toTarget = targetPosition - currentPosition;
	toTarget.y = 0.0f;
	const float distance = Vector3Math::Length(toTarget);
	if (distance <= 0.0001f) {
		return {};
	}

	const float moveDistance = moveSpeed_ * deltaTime;
	return toTarget * (std::min)(1.0f, moveDistance / distance);
}

float BossMovement::GetMovementRadius(float arenaRadius, float bodyRadius) const {
	return (std::max)(0.0f, (std::min)(bounceRadius_, arenaRadius - bodyRadius));
}

void BossMovement::DrawBoundary(const Vector3& arenaCenter, float arenaRadius, float bodyRadius) const {
#ifdef _DEBUG
	if (!isBoundaryVisible_ || (currentType_ != Type::kBounce && currentType_ != Type::kKeepDistance)) {
		return;
	}

	constexpr uint32_t kSegmentCount = 32;
	constexpr float kDrawHeight = 0.05f;
	constexpr Vector4 kColor = { 1.0f, 0.55f, 0.12f, 1.0f };
	const float radius = GetMovementRadius(arenaRadius, bodyRadius);
	for (uint32_t i = 0; i < kSegmentCount; ++i) {
		const float beginAngle = (2.0f * std::numbers::pi_v<float> * static_cast<float>(i)) / kSegmentCount;
		const float endAngle = (2.0f * std::numbers::pi_v<float> * static_cast<float>(i + 1)) / kSegmentCount;
		const Vector3 begin = arenaCenter + Vector3{ std::cos(beginAngle) * radius, kDrawHeight, std::sin(beginAngle) * radius };
		const Vector3 end = arenaCenter + Vector3{ std::cos(endAngle) * radius, kDrawHeight, std::sin(endAngle) * radius };
		DrawLine(begin, end, kColor);
	}

#endif
}

void BossMovement::RegisterGlobalVariables(const char* groupName) {
	GetGlobalVariables()->AddItem(groupName, "kMoveSpeed", moveSpeed_);
	GetGlobalVariables()->AddItem(groupName, "kBounceMoveRadius", bounceRadius_);
	GetGlobalVariables()->AddItem(groupName, "kBounceRandomAngle", bounceRandomAngle_);
	GetGlobalVariables()->AddItem(groupName, "kCircleCenter", circleCenter_);
	GetGlobalVariables()->AddItem(groupName, "kCircleMoveRadius", circleRadius_);
	GetGlobalVariables()->AddItem(groupName, "kCircleAngularSpeed", circleAngularSpeed_);
	GetGlobalVariables()->AddItem(groupName, "kKeepDistance", keepDistance_);
	GetGlobalVariables()->AddItem(groupName, "kKeepDistanceMoveSpeed", keepDistanceMoveSpeed_);
	GetGlobalVariables()->AddItem(groupName, "kKeepDistanceWaitTime", keepDistanceWaitTime_);
	GetGlobalVariables()->AddItem(groupName, "kPlayerOrbitDistance", playerOrbitDistance_);
	GetGlobalVariables()->AddItem(groupName, "kPlayerOrbitAngularSpeed", playerOrbitAngularSpeed_);
	for (size_t i = 0; i < phaseTypes_.size(); ++i) {
		GetGlobalVariables()->AddItem(groupName, "kPhaseMovementType" + std::to_string(i + 1), static_cast<int32_t>(phaseTypes_[i]));
	}

}

void BossMovement::ApplyGlobalVariables(const char* groupName) {
	moveSpeed_ = GetGlobalVariables()->GetValue<float>(groupName, "kMoveSpeed");
	bounceRadius_ = GetGlobalVariables()->GetValue<float>(groupName, "kBounceMoveRadius");
	bounceRandomAngle_ = GetGlobalVariables()->GetValue<float>(groupName, "kBounceRandomAngle");
	circleCenter_ = GetGlobalVariables()->GetValue<Vector3>(groupName, "kCircleCenter");
	circleRadius_ = GetGlobalVariables()->GetValue<float>(groupName, "kCircleMoveRadius");
	circleAngularSpeed_ = GetGlobalVariables()->GetValue<float>(groupName, "kCircleAngularSpeed");
	keepDistance_ = GetGlobalVariables()->GetValue<float>(groupName, "kKeepDistance");
	keepDistanceMoveSpeed_ = GetGlobalVariables()->GetValue<float>(groupName, "kKeepDistanceMoveSpeed");
	keepDistanceWaitTime_ = GetGlobalVariables()->GetValue<float>(groupName, "kKeepDistanceWaitTime");
	playerOrbitDistance_ = GetGlobalVariables()->GetValue<float>(groupName, "kPlayerOrbitDistance");
	playerOrbitAngularSpeed_ = GetGlobalVariables()->GetValue<float>(groupName, "kPlayerOrbitAngularSpeed");
	for (size_t i = 0; i < phaseTypes_.size(); ++i) {
		const int32_t movementType = GetGlobalVariables()->GetValue<int32_t>(groupName, "kPhaseMovementType" + std::to_string(i + 1));
		phaseTypes_[i] = static_cast<Type>(std::clamp(movementType, 0, static_cast<int32_t>(Type::kOrbitPlayer)));
	}

}

void BossMovement::ImGuiSetting(const char* groupName, int32_t phaseIndex) {
#ifdef USE_IMGUI
	const char* movementTypeNames[] = { "直線反射", "中心を周回", "プレイヤーから距離を取る", "プレイヤーを周回" };
	bool changed = false;
	ImGui::Text("フェーズごとの移動");
	for (size_t i = 0; i < phaseTypes_.size(); ++i) {
		ImGui::PushID(static_cast<int32_t>(i));
		int32_t movementType = static_cast<int32_t>(phaseTypes_[i]);
		if (ImGui::Combo(("フェーズ" + std::to_string(i + 1)).c_str(), &movementType, movementTypeNames, IM_ARRAYSIZE(movementTypeNames))) {
			phaseTypes_[i] = static_cast<Type>(movementType);
			changed = true;
			if (i == static_cast<size_t>((std::max)(phaseIndex, 0))) {
				currentType_ = phaseTypes_[i];
				keepDistancePhase_ = KeepDistancePhase::kMove;
				keepDistanceTimer_ = 0.0f;
			}

		}

		ImGui::PopID();
	}

	changed = ImGui::DragFloat("移動速度", &moveSpeed_, 0.1f) || changed;
	ImGui::Checkbox("反射・逃走範囲を表示", &isBoundaryVisible_);
	if (ImGui::TreeNode("移動パラメータ")) {
		changed = ImGui::DragFloat("反射・逃走範囲の半径", &bounceRadius_, 0.1f) || changed;
		changed = ImGui::DragFloat("反射角度のランダム幅", &bounceRandomAngle_, 0.5f) || changed;
		changed = ImGui::DragFloat3("周回の基準位置", &circleCenter_.x, 0.1f) || changed;
		changed = ImGui::DragFloat("中心周回の半径", &circleRadius_, 0.1f) || changed;
		changed = ImGui::DragFloat("中心周回の角速度", &circleAngularSpeed_, 0.01f) || changed;
		changed = ImGui::DragFloat("距離を取る距離", &keepDistance_, 0.1f) || changed;
		changed = ImGui::DragFloat("距離を取る移動速度", &keepDistanceMoveSpeed_, 0.1f) || changed;
		changed = ImGui::DragFloat("距離を取った後の待機", &keepDistanceWaitTime_, 0.05f) || changed;
		changed = ImGui::DragFloat("プレイヤー周回の距離", &playerOrbitDistance_, 0.1f) || changed;
		changed = ImGui::DragFloat("プレイヤー周回の角速度", &playerOrbitAngularSpeed_, 0.01f) || changed;
		ImGui::TreePop();
	}

	if (changed) {
		GetGlobalVariables()->SetValue(groupName, "kMoveSpeed", moveSpeed_);
		GetGlobalVariables()->SetValue(groupName, "kBounceMoveRadius", bounceRadius_);
		GetGlobalVariables()->SetValue(groupName, "kBounceRandomAngle", bounceRandomAngle_);
		GetGlobalVariables()->SetValue(groupName, "kCircleCenter", circleCenter_);
		GetGlobalVariables()->SetValue(groupName, "kCircleMoveRadius", circleRadius_);
		GetGlobalVariables()->SetValue(groupName, "kCircleAngularSpeed", circleAngularSpeed_);
		GetGlobalVariables()->SetValue(groupName, "kKeepDistance", keepDistance_);
		GetGlobalVariables()->SetValue(groupName, "kKeepDistanceMoveSpeed", keepDistanceMoveSpeed_);
		GetGlobalVariables()->SetValue(groupName, "kKeepDistanceWaitTime", keepDistanceWaitTime_);
		GetGlobalVariables()->SetValue(groupName, "kPlayerOrbitDistance", playerOrbitDistance_);
		GetGlobalVariables()->SetValue(groupName, "kPlayerOrbitAngularSpeed", playerOrbitAngularSpeed_);
		for (size_t i = 0; i < phaseTypes_.size(); ++i) {
			GetGlobalVariables()->SetValue(groupName, "kPhaseMovementType" + std::to_string(i + 1), static_cast<int32_t>(phaseTypes_[i]));
		}

	}

#endif
}
