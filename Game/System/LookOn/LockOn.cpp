#include "LockOn.h"
#include <cfloat>
#include <cmath>

using namespace NemoEngine;

//==================ロックオンシステム==================
void LockOn::Initialize() {

}

void LockOn::Update(std::list<std::unique_ptr<Enemy>>& enemies, const Camera& camera, const Vector3& playerPosition) {
	if (target_) {
		UpdateLocked(enemies, playerPosition);
	} else {
		UpdateUnLocked(enemies, camera);
	}
}


void LockOn::UpdateLocked(const std::list<std::unique_ptr<Enemy>>& enemies, const Vector3& playerPosition) {
	if (IsPadTrigger(PadButton::RightStick)) {
		target_ = nullptr;
		return;
	}

	Vector2 stick = GetRightStick();
	float stickLengthSq = stick.x * stick.x + stick.y * stick.y;

	if (stickLengthSq <= kSwapInputReleaseThreshold_ * kSwapInputReleaseThreshold_) {
		isSwapInputReady_ = true;
		return;
	}

	if (!isSwapInputReady_ || stickLengthSq < kSwapInputThreshold_ * kSwapInputThreshold_) {
		return;
	}

	Enemy* swapTarget = FindSwapTarget(enemies, playerPosition, stick);
	if (swapTarget) {
		target_ = swapTarget;
	}

	isSwapInputReady_ = false;
}

void LockOn::UpdateUnLocked(std::list<std::unique_ptr<Enemy>>& enemies, const Camera& camera) {
	if (IsPadTrigger(PadButton::RightStick)) {
		target_ = FindTarget(enemies, camera);
	}
}


//================ターゲットがViewのなかにいるか================
bool LockOn::IsTargetInView(const Vector3& enemyWorld, const Vector3& positionView) {
	if (kMinDistance <= positionView.z && positionView.z <= kMaxDistance) {
		float arcTangent = std::atan2(std::sqrt(positionView.x * positionView.x + positionView.y * positionView.y), positionView.z);

		if (std::abs(arcTangent) <= AngleMath::DegreeToRadian(kAngleRangeDeg_)) {
			return true;
		}
	}

	return false;
}

//================ターゲットを検索================
Enemy* LockOn::FindTarget(std::list<std::unique_ptr<Enemy>>& enemies, const Camera& camera) {
	std::list<std::pair<float, Enemy*>> targets_;

	for (const std::unique_ptr<Enemy>& enemy : enemies) {
		Vector3 enemyWorld = enemy->GetWorldTransform().translate;
		Vector3 positionView = TransformCoord(enemyWorld, camera.GetViewMatrix());

		if (IsTargetInView(enemyWorld, positionView)) {
			targets_.emplace_back(positionView.z, enemy.get());
		}
	}

	if (!targets_.empty()) {
		targets_.sort();
		return targets_.front().second;
	}

	return nullptr;
}

//================ターゲット切り替え先を検索================
Enemy* LockOn::FindSwapTarget(const std::list<std::unique_ptr<Enemy>>& enemies, const Vector3& playerPosition, const Vector2& inputDirection) const {
	// スティック入力を切替先の目標角度へ変換
	float desiredAngle = 0.0f;
	if (std::abs(inputDirection.x) >= std::abs(inputDirection.y)) {
		desiredAngle = inputDirection.x > 0.0f ? -AngleMath::DegreeToRadian(90.0f) : AngleMath::DegreeToRadian(90.0f);
	} else {
		desiredAngle = inputDirection.y > 0.0f ? AngleMath::DegreeToRadian(180.0f) : 0.0f;
	}

	// 入力方向に最も近い候補の角度差を探す
	float smallestAngleDifference = FLT_MAX;

	for (const std::unique_ptr<Enemy>& enemy : enemies) {
		if (enemy.get() == target_) {
			continue;
		}

		Vector3 candidatePosition = enemy->GetWorldTransform().translate;
		Vector3 fromPlayer = candidatePosition - playerPosition;
		fromPlayer.y = 0.0f;

		// プレイヤーから遠すぎる敵は候補にしない
		if (Vector3Math::LengthSq(fromPlayer) > kMaxDistance * kMaxDistance) {
			continue;
		}

		float candidateAngle = GetSwapTargetAngle(playerPosition, candidatePosition);
		float angleDifference = std::atan2(std::sin(candidateAngle - desiredAngle), std::cos(candidateAngle - desiredAngle));
		angleDifference = std::abs(angleDifference);

		if (angleDifference < smallestAngleDifference) {
			smallestAngleDifference = angleDifference;
		}
	}

	// 切替可能な候補が存在しない
	if (smallestAngleDifference == FLT_MAX) {
		return nullptr;
	}

	// 方向が近い候補の中から、現在の敵に最も近い敵を選ぶ
	Enemy* closestTarget = nullptr;
	float closestDistance = FLT_MAX;
	float closestAngleDifference = FLT_MAX;
	float maxSelectableAngle = smallestAngleDifference + AngleMath::DegreeToRadian(kSwapAngleToleranceDeg_);

	for (const std::unique_ptr<Enemy>& enemy : enemies) {
		if (enemy.get() == target_) {
			continue;
		}

		Vector3 candidatePosition = enemy->GetWorldTransform().translate;
		Vector3 fromPlayer = candidatePosition - playerPosition;
		fromPlayer.y = 0.0f;

		if (Vector3Math::LengthSq(fromPlayer) > kMaxDistance * kMaxDistance) {
			continue;
		}

		float candidateAngle = GetSwapTargetAngle(playerPosition, candidatePosition);
		float angleDifference = std::atan2(std::sin(candidateAngle - desiredAngle), std::cos(candidateAngle - desiredAngle));
		angleDifference = std::abs(angleDifference);

		// 最小角度との差が許容範囲を超える候補は除外
		if (angleDifference > maxSelectableAngle) {
			continue;
		}

		float candidateDistance = Vector3Math::LengthSq(candidatePosition - target_->GetWorldTransform().translate);
		if (candidateDistance < closestDistance || (candidateDistance == closestDistance && angleDifference < closestAngleDifference)) {
			closestTarget = enemy.get();
			closestDistance = candidateDistance;
			closestAngleDifference = angleDifference;
		}
	}

	return closestTarget;
}

//================Player方向を0度とした切り替え角度を取得================
float LockOn::GetSwapTargetAngle(const Vector3& playerPosition, const Vector3& candidatePosition) const {
	Vector3 targetPosition = target_->GetWorldTransform().translate;
	Vector3 targetToPlayer = playerPosition - targetPosition;
	Vector3 targetToCandidate = candidatePosition - targetPosition;
	targetToPlayer.y = 0.0f;
	targetToCandidate.y = 0.0f;

	if (Vector3Math::LengthSq(targetToPlayer) <= 0.0001f || Vector3Math::LengthSq(targetToCandidate) <= 0.0001f) {
		return 0.0f;
	}

	targetToPlayer = Vector3Math::Normalize(targetToPlayer);
	targetToCandidate = Vector3Math::Normalize(targetToCandidate);

	float sin = Vector3Math::Dot(Vector3(0.0f, 1.0f, 0.0f), Vector3Math::Cross(targetToPlayer, targetToCandidate));
	float cos = Vector3Math::Dot(targetToPlayer, targetToCandidate);
	return std::atan2(sin, cos);
}

//================ターゲットの位置を取得================
Vector3 LockOn::GetTargetPosition() const {
	if (target_) {
		return target_->GetWorldTransform().translate;
	}

	return Vector3();
}
