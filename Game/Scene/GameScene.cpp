#include "GameScene.h"

void GameScene::Initialize() {
	RegisterGlobalVariables();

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
	enemy_->SetPlayerData(playerData);
	enemy_->Update();
};


void GameScene::Draw() {
	AxisDraw();
	bulletManger_.Draw();
	player_->Draw();
	enemy_->Draw();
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