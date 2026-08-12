#include "GameScene.h"
#include <fstream>
#include "nlohmann/json.hpp"

using namespace NemoEngine;

void GameScene::Initialize() {
	RegisterGlobalVariables();

	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize();
	ground_ = std::make_unique<Ground>();
	ground_->Initialize();

	Vector2 resolution = GetResolution();
	followCamera_.Initialize(resolution.x, resolution.y);
	SetActiveCamera(&followCamera_);

#ifdef _DEBUG
	debugCamera_.SetFarZ(500.0f);
#endif // _DEBUG
	lockOn_ = std::make_unique<LockOn>();
	lockOn_->Initialize();
	reticle_.Initialize();
	followCamera_.SetLockOn(lockOn_.get());

	playerBodyModel_ = ModelLoad("resources/Models/PlayerParts/float_Body.obj");
	playerHeadModel_ = ModelLoad("resources/Models/PlayerParts/float_Head.obj");
	playerArm_LModel_ = ModelLoad("resources/Models/PlayerParts/float_L_arm.obj");
	playerArm_RModel_ = ModelLoad("resources/Models/PlayerParts/float_R_arm.obj");
	playerWeapon_ = ModelLoad("resources/Models/Weapon/PlayerWeapon.obj");
	std::map<std::string, Model*> playerModels;
	playerModels["Body"] = &playerBodyModel_;
	playerModels["Head"] = &playerHeadModel_;
	playerModels["Arm_L"] = &playerArm_LModel_;
	playerModels["Arm_R"] = &playerArm_RModel_;
	playerModels["Weapon"] = &playerWeapon_;
	player_ = std::make_unique<Player>();
	player_->Initialize(playerModels);
	player_->SetCameraTransform(&followCamera_.GetTransform());
	player_->SetLockOn(lockOn_.get());

	followCamera_.SetTarget(&player_->GetWorldTransform());

	enemyBodyModel_ = ModelLoad("resources/Models/Enemy/EnemyBody.obj");
	enemyArm_LModel_ = ModelLoad("resources/Models/Enemy/EnemyArm_L.obj");
	enemyArm_RModel_ = ModelLoad("resources/Models/Enemy/EnemyArm_R.obj");
	enemyModels_["Body"] = &enemyBodyModel_;
	enemyModels_["Arm_L"] = &enemyArm_LModel_;
	enemyModels_["Arm_R"] = &enemyArm_RModel_;


	LoadEnemies();
}


void GameScene::Update() {
#ifdef _DEBUG
	NemoEngine::GetGlobalVariables()->Update();
#endif // _DEBUG

	ApplyGlobalVariables();
	player_->Update();

	for (std::unique_ptr<Enemy>& enemy : enemies_) {
		enemy->Update();
	}

	lockOn_->Update(enemies_, followCamera_, player_->GetWorldTransform().translate);
};


void GameScene::PostUpdate() {
	player_->PostUpdate();
	for (std::unique_ptr<Enemy>& enemy : enemies_) {
		enemy->PostUpdate();
	}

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
	for (std::unique_ptr<Enemy>& enemy : enemies_) {
		enemy->Draw();
	}


	reticle_.Draw(*lockOn_.get(), followCamera_);
#ifdef _DEBUG
	followCamera_.DrawDebugZone();
#endif // _DEBUG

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
	FollowCamera::RegisterGlobalVariables();
}

void GameScene::ApplyGlobalVariables() {
	Player::ApplyGlobalVariables();
	Enemy::ApplyGlobalVariables();
	FollowCamera::ApplyGlobalVariables();
}


PlayerContextData GameScene::CreatePlayerContext() const {
	PlayerContextData playerData = { player_->GetWorldTransform() ,player_->GetSize() };
	return playerData;
}



void GameScene::LoadEnemies() {
	std::ifstream file("resources/GameAsset/enemyPop.json");
	assert(file.is_open());

	nlohmann::json root;
	file >> root;
	file.close();

	for (const nlohmann::json& enemyJson : root["enemies"]) {
		std::unique_ptr<Enemy> enemy = std::make_unique<Enemy>();
		enemy->Initialize(enemyModels_);

		const nlohmann::json& position = enemyJson["position"];
		enemy->SetTranslate({ position[0].get<float>(),position[1].get<float>(),position[2].get<float>() });

		enemies_.push_back(std::move(enemy));
	}
}
