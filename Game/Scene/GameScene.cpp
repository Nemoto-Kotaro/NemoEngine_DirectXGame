#include "GameScene.h"

void GameScene::Initialize() {
	RegisterGlobalVariables();
	skyDome_.Initialize();
	ground_.Initialize();

	Vector2 resolution = NemoEngine::GetResolution();
	railCamera_.Initialize(resolution.x, resolution.y);

	SetActiveCamera(&railCamera_);
#ifdef _DEBUG
	debugCamera_.SetFarZ(500.0f);
#endif // _DEBUG

	player_ = std::make_unique<Player>();
	player_->Initialize(&bulletManger_, railCamera_.GetCameraTransformPtr());
	enemy_ = std::make_unique<Enemy>();
	enemy_->Initialize(&bulletManger_, railCamera_.GetCameraTransformPtr());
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
};


void GameScene::PostUpdate() {
	player_->PostUpdate();
	if (enemy_) {
	enemy_->PostUpdate();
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
}

void GameScene::Draw() {
	AxisDraw();
	skyDome_.Draw();
	ground_.Draw();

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
	PlayerContextData playerData = { player_->GetWorldTransform() ,player_->GetSize() };
	return playerData;
}



