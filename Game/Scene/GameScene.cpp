#include "GameScene.h"

void GameScene::Initialize() {
	RegisterGlobalVariables();

	player_ = std::make_unique<Player>();
	player_->Initialize();

}


void GameScene::Update() {
	ApplyGlobalVariables();

	player_->Update();
};


void GameScene::Draw() {
	AxisDraw();
	player_->Draw();
}





void GameScene::RegisterGlobalVariables() {
	Player::RegisterGlobalVariables();
}

void GameScene::ApplyGlobalVariables() {
	Player::ApplyGlobalVariables();
}