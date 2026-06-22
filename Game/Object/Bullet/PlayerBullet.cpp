#include "PlayerBullet.h"



void PlayerBullet::Initialize(Vector3 spawnPoint) {
	model_ = NemoEngine::ModelLoad("resources/Models/Bullet/Bullet.obj");
	texture_ = NemoEngine::TextureLoad("resources/Textures/black.png");
	model_.texture_ = texture_;

	transform_.translate = spawnPoint;
}



void PlayerBullet::Update() {

}



void PlayerBullet::Draw() {
	NemoEngine::DrawModel(model_,transform_);
}