#include "LockOn.h"



void LockOn::Initialize() {
	lockOnSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/reticle2D.png");

}

void LockOn::Update(Player* player, std::list<std::unique_ptr<Enemy>>& enemies, const Camera& camera) {
	std::list<std::pair<float, Enemy*>> targets_;


	Vector3 playerWorld = player->GetTransform().translate;
	Vector3 playerView = TransformCoord(playerWorld, camera.GetViewMatrix());

	for (const std::unique_ptr<Enemy>& enemy : enemies) {
		Vector3 enemyWorld = enemy->GetTransform().translate;

		if (TransformCoord(enemyWorld, camera.GetViewMatrix()).z <= playerView.z) {
			continue;
		}


		Vector3 positionScreen = Project(enemyWorld, 0.0f, 0.0f, camera.Get2DTargetScreenSize().x, camera.Get2DTargetScreenSize().y, camera.GetViewProjection3DMatrix());
		Vector2 positionScreenV2 = { positionScreen.x,positionScreen.y };
		float distance = Vector2Math::Distance(player->Get2DReticlePosition(), positionScreenV2);
		if (distance <= kDistanceLockOn) {
			targets_.emplace_back(std::make_pair(distance, enemy.get()));
		}
	}

	target_ = nullptr;
	if (!targets_.empty()) {
		targets_.sort();
		target_ = targets_.front().second;

		Vector3 positionScreen = Project(target_->GetTransform().translate, 0.0f, 0.0f, camera.Get2DTargetScreenSize().x, camera.Get2DTargetScreenSize().y, camera.GetViewProjection3DMatrix());
		targetTransform_.position = { positionScreen.x,positionScreen.y };

	}
}

void LockOn::Draw() {
	if (target_) {
		NemoEngine::DrawSprite(lockOnSprite_, targetTransform_);
	}
}