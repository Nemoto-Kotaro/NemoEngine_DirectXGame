#include "GameScene.h"
#include <fstream>

void GameScene::Initialize() {
	RegisterGlobalVariables();

	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize();
	ground_ = std::make_unique<Ground>();
	ground_->Initialize();

	Vector2 resolution = NemoEngine::GetResolution();
	followCamera_.Initialize(resolution.x, resolution.y);
	SetActiveCamera(&followCamera_);

#ifdef _DEBUG
	debugCamera_.SetFarZ(500.0f);
#endif // _DEBUG

	player_ = std::make_unique<Player>();
	player_->Initialize();
	player_->SetCameraTransform(&followCamera_.GetTransform());


	followCamera_.SetTarget(&player_->GetTransform());

}


void GameScene::Update() {
	ApplyGlobalVariables();

	player_->Update();
	PlayerContextData playerData = CreatePlayerContext();

};


void GameScene::PostUpdate() {
	player_->PostUpdate();

	ResolveCollisions();

	if (player_) {
		if (player_->IsDead()) {
			//デバックで面倒だから消さないでおく
		}
	}
}

void GameScene::Draw() {
	AxisDraw();
	skyDome_->Draw();
	ground_->Draw();

	player_->Draw();

}


void GameScene::ResolveCollisions() {
	//当たり判定
	collisionManager_.ClearColliders();


	collisionManager_.AddColliders(player_->GetColliderPtr());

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
