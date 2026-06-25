#include "GameScene.h"

void GameScene::Initialize() {
	RegisterGlobalVariables();
	skyDome_.Initialize();

	player_ = std::make_unique<Player>();
	player_->Initialize(&bulletManger_);
	enemy_ = std::make_unique<Enemy>();
	enemy_->Initialize(&bulletManger_);

}


void GameScene::Update() {
	ApplyGlobalVariables();
	bulletManger_.Update();
	player_->Update();
	PlayerContextData playerData = CreatePlayerContext();
	if (enemy_) {
		enemy_->SetPlayerData(playerData);
		enemy_->Update();
	}

	ResolveCollisions();

	if (enemy_) {
		if (enemy_->IsDead()) {
			enemy_.reset();
		}
	}

	if (player_) {
		if (player_->IsDead()) {
			//デバックで面倒だから消さないでおく
		}
	}
};


void GameScene::Draw() {
	AxisDraw();
	skyDome_.Draw();

	bulletManger_.Draw();
	player_->Draw();
	if (enemy_) {
		enemy_->Draw();
	}
}


void GameScene::ResolveCollisions() {
	//当たり判定
	collisionManager_.ClearColliders();

	if (enemy_) {
		collisionManager_.AddColliders(enemy_->GetColliderPtr());
	}

	collisionManager_.AddColliders(player_->GetColliderPtr());
	for (auto& bullet : bulletManger_.GetPlayerBullets()) {
		collisionManager_.AddColliders(bullet->GetColliderPtr());
	}

	for (auto& bullet : bulletManger_.GetEnemyBullets()) {
		collisionManager_.AddColliders(bullet->GetColliderPtr());
	}

	collisionManager_.CheckAllCollisions();
}


void GameScene::RegisterGlobalVariables() {
	Player::RegisterGlobalVariables();
}

void GameScene::ApplyGlobalVariables() {
	Player::ApplyGlobalVariables();
}


PlayerContextData GameScene::CreatePlayerContext() const {
	PlayerContextData playerData = { player_->GetTransform() ,player_->GetSize() };
	return playerData;
}



