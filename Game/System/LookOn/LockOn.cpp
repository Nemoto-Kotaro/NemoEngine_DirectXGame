#include "LockOn.h"
#include <cfloat>
#include <cmath>

using namespace NemoEngine;

// ============================================================
// 初期化と候補設定
// ============================================================

void LockOn::Initialize() {
	targets_.clear();
	targetIndex_ = -1;
}

void LockOn::SetTargets(const std::vector<LockOnTarget>& targets) {
	const Transform* currentTarget = ExistTarget() ? targets_[targetIndex_].transform : nullptr;
	targets_ = targets;
	targetIndex_ = -1;
	for (size_t i = 0; i < targets_.size(); ++i) {
		if (targets_[i].transform == currentTarget) {
			targetIndex_ = static_cast<int32_t>(i);
			break;
		}

	}

	isSwapInputReady_ = true;
}

void LockOn::LockTarget(const Transform* target) {
	targetIndex_ = -1;
	for (size_t i = 0; i < targets_.size(); ++i) {
		if (targets_[i].transform == target) {
			targetIndex_ = static_cast<int32_t>(i);
			break;
		}

	}

	isSwapInputReady_ = true;
}

void LockOn::Unlock() {
	targetIndex_ = -1;
	isSwapInputReady_ = true;
}

// ============================================================
// ターゲット切り替え
// ============================================================

void LockOn::Update(const Camera& camera) {
	if (IsPadTrigger(PadButton::RightStick) || IsKeyTrigger(DIK_Q)) {
		targetIndex_ = ExistTarget() ? -1 : FindTarget(camera);
		isSwapInputReady_ = true;
		return;
	}

	if (ExistTarget()) {
		UpdateLocked(camera);
	}

}

bool LockOn::ExistTarget() const {
	return targetIndex_ >= 0 && targetIndex_ < static_cast<int32_t>(targets_.size()) && targets_[targetIndex_].transform != nullptr;
}

Vector3 LockOn::GetTargetPosition() const {
	return ExistTarget() ? targets_[targetIndex_].transform->translate : Vector3{};
}

float LockOn::GetTargetRadius() const {
	return ExistTarget() ? targets_[targetIndex_].radius : 0.0f;
}

// ============================================================
// ロック中のターゲット切り替え
// ============================================================

void LockOn::UpdateLocked(const Camera& camera) {
	const Vector2 stick = GetRightStick();
	const float stickLengthSq = stick.x * stick.x + stick.y * stick.y;
	if (stickLengthSq <= kSwapInputReleaseThreshold_ * kSwapInputReleaseThreshold_) {
		isSwapInputReady_ = true;
		return;
	}

	if (!isSwapInputReady_ || stickLengthSq < kSwapInputThreshold_ * kSwapInputThreshold_) {
		return;
	}

	const int32_t swapTargetIndex = FindSwapTarget(camera, stick);
	if (swapTargetIndex >= 0) {
		targetIndex_ = swapTargetIndex;
	}

	isSwapInputReady_ = false;
}

// ============================================================
// ターゲット検索
// ============================================================

bool LockOn::IsTargetInView(const Vector3& positionView) const {
	if (positionView.z < kMinDistance_ || positionView.z > kMaxDistance_) {
		return false;
	}

	const float viewAngle = std::atan2(std::sqrt(positionView.x * positionView.x + positionView.y * positionView.y), positionView.z);
	return std::abs(viewAngle) <= AngleMath::DegreeToRadian(kAngleRangeDeg_);
}

int32_t LockOn::FindTarget(const Camera& camera) const {
	int32_t closestIndex = -1;
	float closestDistance = FLT_MAX;

	for (size_t i = 0; i < targets_.size(); ++i) {
		if (!targets_[i].transform) {
			continue;
		}

		const Vector3 positionView = TransformCoord(targets_[i].transform->translate, camera.GetViewMatrix());
		if (IsTargetInView(positionView) && positionView.z < closestDistance) {
			closestIndex = static_cast<int32_t>(i);
			closestDistance = positionView.z;
		}

	}

	return closestIndex;
}

int32_t LockOn::FindSwapTarget(const Camera& camera, const Vector2& inputDirection) const {
	if (!ExistTarget()) {
		return -1;
	}

	Vector2 desiredDirection = { inputDirection.x, -inputDirection.y };
	const float desiredLength = std::sqrt(desiredDirection.x * desiredDirection.x + desiredDirection.y * desiredDirection.y);
	if (desiredLength <= 0.0001f) {
		return -1;
	}

	desiredDirection /= desiredLength;

	const Vector2 currentScreenPosition = camera.WorldToScreen(targets_[targetIndex_].transform->translate);
	int32_t bestIndex = -1;
	float bestDot = 0.0f;

	for (size_t i = 0; i < targets_.size(); ++i) {
		if (static_cast<int32_t>(i) == targetIndex_ || !targets_[i].transform) {
			continue;
		}

		Vector2 screenDirection = camera.WorldToScreen(targets_[i].transform->translate) - currentScreenPosition;
		const float screenDistance = std::sqrt(screenDirection.x * screenDirection.x + screenDirection.y * screenDirection.y);
		if (screenDistance <= 0.0001f) {
			continue;
		}

		screenDirection /= screenDistance;

		const float directionDot = screenDirection.x * desiredDirection.x + screenDirection.y * desiredDirection.y;
		if (directionDot > bestDot) {
			bestIndex = static_cast<int32_t>(i);
			bestDot = directionDot;
		}

	}

	return bestIndex;
}
