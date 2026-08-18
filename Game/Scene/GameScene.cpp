#include "GameScene.h"
#include "ResultScene.h"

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

	lockOn_ = std::make_unique<LockOn>();
	lockOn_->Initialize();
	reticle_.Initialize();
	followCamera_.SetLockOn(lockOn_.get());

	playerBodyModel_ = ModelLoad("resources/Models/PlayerParts/float_Body.obj");
	playerHeadModel_ = ModelLoad("resources/Models/PlayerParts/float_Head.obj");
	playerArmLModel_ = ModelLoad("resources/Models/PlayerParts/float_L_arm.obj");
	playerArmRModel_ = ModelLoad("resources/Models/PlayerParts/float_R_arm.obj");
	playerWeaponModel_ = ModelLoad("resources/Models/Weapon/PlayerWeapon.obj");
	std::map<std::string, Model*> playerModels;
	playerModels["Body"] = &playerBodyModel_;
	playerModels["Head"] = &playerHeadModel_;
	playerModels["Arm_L"] = &playerArmLModel_;
	playerModels["Arm_R"] = &playerArmRModel_;
	playerModels["Weapon"] = &playerWeaponModel_;

	player_ = std::make_unique<Player>();
	player_->Initialize(playerModels);
	player_->SetCameraTransform(&followCamera_.GetTransform());
	followCamera_.SetTarget(&player_->GetWorldTransform());

	boss_ = std::make_unique<Boss>();
	boss_->Initialize();
}

void GameScene::Update() {
#ifdef _DEBUG
	NemoEngine::GetGlobalVariables()->Update();
#endif // _DEBUG

	ApplyGlobalVariables();
	player_->Update();
	boss_->Update();

	// 仮の終了条件。実装後はBossの弱点HPとPlayerのHPで切り替える。
	if (IsKeyTrigger(DIK_C)) {
		ChangeScene(std::make_unique<ResultScene>(BattleResult::kClear));
	}

	if (IsKeyTrigger(DIK_G)) {
		ChangeScene(std::make_unique<ResultScene>(BattleResult::kGameOver));
	}

}

void GameScene::PostUpdate() {
	player_->PostUpdate();
	boss_->PostUpdate();
	ResolveCollisions();
}

void GameScene::Draw() {
	AxisDraw();
	skyDome_->Draw();
	ground_->Draw();
	player_->Draw();
	boss_->Draw();
	collisionManager_.DebugDraw();
	reticle_.Draw(*lockOn_, followCamera_);

#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: GameScene");
	ImGui::Text("C: Clear / G: Game Over");
	ImGui::End();
#endif
}

void GameScene::RegisterGlobalVariables() {
	Player::RegisterGlobalVariables();
	FollowCamera::RegisterGlobalVariables();
}

void GameScene::ApplyGlobalVariables() {
	Player::ApplyGlobalVariables();
	FollowCamera::ApplyGlobalVariables();
}

void GameScene::ResolveCollisions() {
	collisionManager_.ClearColliders();
	collisionManager_.AddColliders(player_->GetColliderPtr());

	// TODO: Hammer、最下段Piece、WeakPoint、HandAttackを登録する。
	collisionManager_.CheckAllCollisions();
}
