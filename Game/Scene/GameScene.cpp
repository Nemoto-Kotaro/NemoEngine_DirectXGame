#include "GameScene.h"

void GameScene::Initialize() {
	RegisterGlobalVariables();

	player_ = std::make_unique<Player>();
	player_->Initialize();
	enemy_ = std::make_unique<Enemy>();
	enemy_->Initialize();

}


void GameScene::Update() {
	ApplyGlobalVariables();

	player_->Update();
	enemy_->Update();
};


void GameScene::Draw() {
	AxisDraw();
	player_->Draw();
	enemy_->Draw();
}





void GameScene::RegisterGlobalVariables() {
	Player::RegisterGlobalVariables();
}

void GameScene::ApplyGlobalVariables() {
	Player::ApplyGlobalVariables();
}