#include "GameScene.h"

void GameScene::Initialize() {
	player_ = std::make_unique<Player>();
	player_->Initialize();
}


void GameScene::Update() {
	player_->Update();
};


void GameScene::Draw() {
	AxisDraw();
	player_->Draw();
}