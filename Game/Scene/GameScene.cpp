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


	playerBodyModel_ = NemoEngine::ModelLoad("resources/Models/PlayerParts/float_Body.obj");
	playerHeadModel_ = NemoEngine::ModelLoad("resources/Models/PlayerParts/float_Head.obj");
	playerArm_LModel_ = NemoEngine::ModelLoad("resources/Models/PlayerParts/float_L_arm.obj");
	playerArm_RModel_ = NemoEngine::ModelLoad("resources/Models/PlayerParts/float_R_arm.obj");
	playerWeapon_ = NemoEngine::ModelLoad("resources/Models/Weapon/PlayerWeapon.obj");
	std::map<std::string, Model*> playerModels;
	playerModels["Body"] = &playerBodyModel_;
	playerModels["Head"] = &playerHeadModel_;
	playerModels["Arm_L"] = &playerArm_LModel_;
	playerModels["Arm_R"] = &playerArm_RModel_;
	playerModels["Weapon"] = &playerWeapon_;
	player_ = std::make_unique<Player>();
	player_->Initialize(playerModels);
	player_->SetCameraTransform(&followCamera_.GetTransform());

	followCamera_.SetTarget(&player_->GetTransform());

	enemyBodyModel_ = NemoEngine::ModelLoad("resources/Models/Enemy/EnemyBody.obj");
	enemyArm_LModel_ = NemoEngine::ModelLoad("resources/Models/Enemy/EnemyArm_L.obj");
	enemyArm_RModel_ = NemoEngine::ModelLoad("resources/Models/Enemy/EnemyArm_R.obj");
	std::map<std::string, Model*> enemyModels;
	enemyModels["Body"] = &enemyBodyModel_;
	enemyModels["Arm_L"] = &enemyArm_LModel_;
	enemyModels["Arm_R"] = &enemyArm_RModel_;
	enemy_ = std::make_unique<Enemy>();
	enemy_->Initialize(enemyModels);
}


void GameScene::Update() {
	ApplyGlobalVariables();

	player_->Update();
	enemy_->Update();
};


void GameScene::PostUpdate() {
	player_->PostUpdate();
	enemy_->PostUpdate();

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
	enemy_->Draw();

}


void GameScene::ResolveCollisions() {
	//当たり判定
	collisionManager_.ClearColliders();


	collisionManager_.AddColliders(player_->GetColliderPtr());

	collisionManager_.CheckAllCollisions();
}


void GameScene::RegisterGlobalVariables() {
	Player::RegisterGlobalVariables();
	Enemy::RegisterGlobalVariables();
}

void GameScene::ApplyGlobalVariables() {
	Player::ApplyGlobalVariables();
	Enemy::ApplyGlobalVariables();
}


PlayerContextData GameScene::CreatePlayerContext() const {
	PlayerContextData playerData = { player_->GetWorldTransform() ,player_->GetSize() };
	return playerData;
}
