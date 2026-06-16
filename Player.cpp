#include "Player.h"
#include <algorithm>



void Player::Initialize(Camera* camera) {
	camera_ = camera;
	sprite_.texture_ = texture;
}

void Player::Update() {
	if (NemoEngine::IsKeyPress(DIK_A)) {
		transform_.position.x -= speed_ * NemoEngine::GetDeltaTime();
	}

	if (NemoEngine::IsKeyPress(DIK_D)) {
		transform_.position.x += speed_ * NemoEngine::GetDeltaTime();
	}

	transform_.position.y = std::clamp(transform_.position.y, 200.0f + (size_.x / 2.0f), 720.0f - (size_.x / 2.0f));

}

void Player::Draw() {
	NemoEngine::DrawSprite(sprite_, transform_);
}