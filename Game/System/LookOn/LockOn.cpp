#include "LockOn.h"

void LockOn::Initialize() {
	lockOnSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/reticle2D.png");

}

void LockOn::Update(std::list<std::unique_ptr<Enemy>>& enemies, const Camera& camera) {

	if (target_) {
		Vector3 targetWorld = target_->GetWorldTransform().translate;
		Vector3 positionView = TransformCoord(targetWorld, camera.GetViewMatrix());
		if (NemoEngine::IsPadTrigger(XINPUT_GAMEPAD_RIGHT_THUMB) || !IsTargetInView(targetWorld, positionView)) {
			target_ = nullptr;
		}

	} else if (NemoEngine::IsPadTrigger(XINPUT_GAMEPAD_RIGHT_THUMB)) {
		target_ = FindTarget(enemies, camera);
	}

	//ターゲットに追従して更新
	if (target_) {
		Vector3 positionScreen = Project(target_->GetWorldTransform().translate, 0.0f, 0.0f, camera.Get2DTargetScreenSize().x, camera.Get2DTargetScreenSize().y, camera.GetViewProjection3DMatrix());
		targetTransform_.position = { positionScreen.x,positionScreen.y };
	}
}

void LockOn::Draw() {
	if (target_) {
		NemoEngine::DrawSprite(lockOnSprite_, targetTransform_);
	}
}


Vector3 LockOn::GetTargetPosition() const {
	if (target_) {
		return target_->GetWorldTransform().translate;
	}

	return Vector3();
}

bool LockOn::IsTargetInView(const Vector3& enemyWorld, const Vector3& positionView) {
	if (kMinDistance <= positionView.z && positionView.z <= kMaxDistance) {
		float arcTangent = std::atan2(std::sqrt(positionView.x * positionView.x + positionView.y * positionView.y), positionView.z);

		if (std::abs(arcTangent) <= AngleMath::DegreeToRadian(kAngleRangeDeg_)) {
			return true;
		}
	}

	return false;
}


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