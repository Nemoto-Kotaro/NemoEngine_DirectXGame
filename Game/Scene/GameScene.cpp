#include "GameScene.h"
#include <fstream>

void GameScene::Initialize() {
	RegisterGlobalVariables();
	skyDome_.Initialize();
	ground_.Initialize();

	Vector2 resolution = NemoEngine::GetResolution();
	railCamera_.Initialize(resolution.x, resolution.y);
	lockOn_.Initialize();

	SetActiveCamera(&railCamera_);
#ifdef _DEBUG
	debugCamera_.SetFarZ(500.0f);
#endif // _DEBUG

	player_ = std::make_unique<Player>();
	player_->Initialize(&bulletManger_, railCamera_.GetCameraTransformPtr(),&railCamera_);
	player_->SetLockOn(&lockOn_);

	LoadEnemyPopData();
}


void GameScene::Update() {
	ApplyGlobalVariables();

	player_->Update();
	PlayerContextData playerData = CreatePlayerContext();

	UpdateEnemyPopCommands();
	for (auto& enemy : enemies_) {
		enemy->SetPlayerData(playerData);
		enemy->Update();
	}

	
	bulletManger_.SetPlayerData(playerData);
	bulletManger_.Update();

	lockOn_.Update(player_.get(), enemies_, railCamera_);
};


void GameScene::PostUpdate() {
	player_->PostUpdate();

	for (auto& enemy : enemies_) {
		enemy->PostUpdate();
	}


	ResolveCollisions();

	enemies_.remove_if([](const std::unique_ptr<Enemy>& enemy) {
		if (enemy->IsDead()) {
			return true;
		}

		return false;
	});

	if (player_) {
		if (player_->IsDead()) {
			//デバックで面倒だから消さないでおく
		}
	}
}

void GameScene::Draw() {
	AxisDraw();
	skyDome_.Draw();
	ground_.Draw();
	lockOn_.Draw();

	bulletManger_.Draw();
	player_->Draw();

	for (auto& enemy : enemies_) {
		enemy->Draw();
	}
}


void GameScene::ResolveCollisions() {
	//当たり判定
	collisionManager_.ClearColliders();

	for (auto& enemy : enemies_) {
		collisionManager_.AddColliders(enemy->GetColliderPtr());
	}

	collisionManager_.AddColliders(player_->GetColliderPtr());
	for (auto& bullet : bulletManger_.GetPlayerBullets()) {
		collisionManager_.AddColliders(bullet->GetColliderPtr());
	}

	for (auto& bullet : bulletManger_.GetEnemyBullets()) {
		collisionManager_.AddColliders(bullet->GetColliderPtr());
	}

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



//====================================================
//敵の読み込み
//====================================================

void GameScene::LoadEnemyPopData() {
	std::ifstream file;
	file.open("resources/GameAsset/enemyPop.csv");
	assert(file.is_open());
	enemyPopCommands << file.rdbuf();
	file.close();
}


void GameScene::UpdateEnemyPopCommands() {
	if (isWait_) {
		waitCount -= NemoEngine::GetDeltaTime();
		if (waitCount <= 0.0f) {
			isWait_ = false;
		}

		return;
	}

	std::string line;
	while (getline(enemyPopCommands, line)) {
		std::istringstream line_stream(line);
		std::string word;
		getline(line_stream, word, ',');

		if (word.find("//") == 0) {
			continue;
		}

		Vector3 spawnPos;

		if (word.find("POP") == 0) {
			getline(line_stream, word, ',');
			spawnPos.x = static_cast<float>(std::atof(word.c_str()));
			getline(line_stream, word, ',');
			spawnPos.y = static_cast<float>(std::atof(word.c_str()));
			getline(line_stream, word, ',');
			spawnPos.z = static_cast<float>(std::atof(word.c_str()));

			std::unique_ptr<Enemy> enemy = std::make_unique<Enemy>();
			enemy->SetLocalTranslate(spawnPos);
			enemy->Initialize(&bulletManger_, railCamera_.GetCameraTransformPtr());

			enemies_.push_back(std::move(enemy));
		} else if(word.find("WAIT") == 0) {
			getline(line_stream,word,',');

			float waitTime = static_cast<float>(std::atof(word.c_str()));

			isWait_ = true;
			waitCount = waitTime;
			break;
		}

	}
}