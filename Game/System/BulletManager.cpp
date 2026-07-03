#include "BulletManager.h"


void BulletManager::AddPlayerBullet(std::unique_ptr<PlayerBullet> bullet) {
	playerBullets_.push_back(std::move(bullet));
}

void BulletManager::AddEnemyBullet(std::unique_ptr<EnemyBullet> bullet) {
	enemyBullets_.push_back(std::move(bullet));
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

	enemyBullets_.remove_if([](const std::unique_ptr<EnemyBullet>& bullet) {
		if (bullet->IsDead()) {
			return true;
		}

		return false;
	});

	for (std::unique_ptr<EnemyBullet>& bullet : enemyBullets_) {
		if (bullet) {
			bullet->SetPlayerData(playerData_);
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

	for (std::unique_ptr<EnemyBullet>& bullet : enemyBullets_) {
		if (bullet) {
			bullet->Draw();
		}
	}
}