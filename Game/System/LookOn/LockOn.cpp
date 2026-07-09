#include "LockOn.h"

//==================ロックオンシステム==================

void LockOn::Initialize() {

}

void LockOn::Update(std::list<std::unique_ptr<Enemy>>& enemies, const Camera& camera) {
	UpdateLocked(camera);
	UpdateUnLocked(enemies, camera);
}




void LockOn::UpdateLocked(const Camera& camera) {
	if (!target_) {
		return;
	}

	Vector3 targetWorld = target_->GetWorldTransform().translate;
	Vector3 positionView = TransformCoord(targetWorld, camera.GetViewMatrix());
	if (NemoEngine::IsPadTrigger(XINPUT_GAMEPAD_RIGHT_THUMB) || !IsTargetInView(targetWorld, positionView)) {
		target_ = nullptr;
	}
}

void LockOn::UpdateUnLocked(std::list<std::unique_ptr<Enemy>>& enemies, const Camera& camera) {
	if (target_) {
		return;
	}

	target_ = FindTarget(enemies, camera);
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

//================ターゲットの位置を取得================
Vector3 LockOn::GetTargetPosition() const {
	if (target_) {
		return target_->GetWorldTransform().translate;
	}

	return Vector3();
}