#include "GameScene.h"

void GameScene::Initialize() {
	player_ = std::make_unique<Player>();
}


void GameScene::Update() {

};


void GameScene::Draw() {
	AxisDraw();

}