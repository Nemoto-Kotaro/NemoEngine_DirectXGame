#include "BulletManager.h"


void BulletManager::AddPlayerBullet(std::unique_ptr<PlayerBullet> bullet) {
	playerBullets_.push_back(std::move(bullet));
}

void BulletManager::Update() {
	playerBullets_.remove_if([](const std::unique_ptr<PlayerBullet>& bullet) {
		if (bullet->IsDead()) {
			return true;
		}

		return false;
	});

	for (std::unique_ptr<PlayerBullet>& bullet : playerBullets_) {
		if (bullet) {
			bullet->Update();
		}
	}
}

void BulletManager::Draw() {
	for (std::unique_ptr<PlayerBullet>& bullet : playerBullets_) {
		if (bullet) {
			bullet->Draw();
		}
	}
}