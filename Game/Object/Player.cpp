#include "Player.h"


void Player::Initialize() {
	model_ = NemoEngine::ModelLoad("resources/Models/ALPlayer/AL3Player.obj");
}


void Player::Update() {

}


void Player::Draw() {
	NemoEngine::DrawModel(model_,transform_);
}