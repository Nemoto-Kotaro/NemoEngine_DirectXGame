#include "Player.h"
#include <algorithm>

void Player::Initialize() {
	model_ = NemoEngine::ModelLoad("resources/Models/ALPlayer/AL3Player.obj");
}


void Player::Update() {

	ImGui::Begin("Player");
	ImGui::DragFloat3("taraslete", &transform_.translate.x, 0.1f);
	ImGui::End();

	Vector3 move = { 0.0f,0.0f,0.0f };

	if (NemoEngine::IsKeyPress(DIK_A)) {
		move.x -= kCharacterSpeed;
	} else if (NemoEngine::IsKeyPress(DIK_D)) {
		move.x += kCharacterSpeed;
	}

	if (NemoEngine::IsKeyPress(DIK_W)) {
		move.y += kCharacterSpeed;
	} else if (NemoEngine::IsKeyPress(DIK_S)) {
		move.y -= kCharacterSpeed;
	}

	transform_.translate += move * NemoEngine::GetDeltaTime();
	transform_.translate.x = std::clamp(transform_.translate.x, -kMoveLimitX + GetHelfSize().x, kMoveLimitX - GetHelfSize().x);
	transform_.translate.y = std::clamp(transform_.translate.y, -kMoveLimitY + GetHelfSize().y, kMoveLimitY - GetHelfSize().y);


}


void Player::Draw() {
	NemoEngine::DrawModel(model_, transform_);
}




void Player::RegisterGlobalVariables() {
	NemoEngine::GetGlobalVariables()->CreatGroup(className);

	NemoEngine::GetGlobalVariables()->AddItem(className, "kCharacterSpeed", kCharacterSpeed);
}

void Player::ApplyGlobalVariables() {
	kCharacterSpeed = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kCharacterSpeed");
}
