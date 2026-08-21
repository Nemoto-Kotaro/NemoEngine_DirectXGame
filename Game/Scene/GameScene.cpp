#include "GameScene.h"
#include "ResultScene.h"
#include <numbers>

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
	bossKomaModel_ = ModelLoad("resources/Models/Boss/koma.obj");
	bossKomaHeadModel_ = ModelLoad("resources/Models/Boss/komaHead.obj");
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
	std::map<std::string, Model*> bossModels;
	bossModels["Koma"] = &bossKomaModel_;
	bossModels["KomaHead"] = &bossKomaHeadModel_;
	boss_->Initialize(bossModels);
	const auto lockOnTargets = boss_->GetLockOnTargets();
	lockOn_->SetTargets(std::vector<const Transform*>(lockOnTargets.begin(), lockOnTargets.end()));
}

void GameScene::Update() {
#ifdef _DEBUG
	NemoEngine::GetGlobalVariables()->Update();
#endif // _DEBUG

	ApplyGlobalVariables();
	lockOn_->Update(followCamera_);
	player_->Update();
	KeepPlayerInsideArena();
	boss_->SetArenaBoundary(arenaCenter_, arenaRadius_);
	boss_->Update();
	if (boss_->ConsumeKomaSpawnImpact() || boss_->ConsumeHeadFallImpact()) {
		followCamera_.StartShake(komaSpawnShakeDuration_, komaSpawnShakeAmplitude_, 30.0f);
	}
	const auto lockOnTargets = boss_->GetLockOnTargets();
	lockOn_->SetTargets(std::vector<const Transform*>(lockOnTargets.begin(), lockOnTargets.end()));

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
	DrawArenaBoundary();
	reticle_.Draw(*lockOn_, followCamera_);

#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: GameScene");
	ImGui::Text("C: Clear / G: Game Over");
	ImGui::Text("Q / Right Stick Press: Lock-on / Unlock");
	ImGui::Text("Right Stick Up / Down: Swap target");
	ImGui::SeparatorText("Arena");
	ImGui::DragFloat3("Arena Center", &arenaCenter_.x, 0.1f);
	ImGui::DragFloat("Arena Radius", &arenaRadius_, 0.1f, 1.0f, 100.0f);
	ImGui::SeparatorText("Koma Spawn Shake");
	ImGui::DragFloat("Shake Duration", &komaSpawnShakeDuration_, 0.01f, 0.0f, 1.0f);
	ImGui::DragFloat3("Shake Amplitude", &komaSpawnShakeAmplitude_.x, 0.01f, 0.0f, 1.0f);
	ImGui::End();


	ImGui::Begin("中間進捗報告");
	ImGui::SetWindowFontScale(2.0f);
	ImGui::Text("だるま落としボスアクション");
	ImGui::Text("吹っ飛ばす挙動〇");
	ImGui::Text("ステージ〇");
	ImGui::Text("カメラ〇");
	ImGui::Text("当たり判定〇");
	ImGui::Text("ボス挙動×、ボスのモデル〇？");
	ImGui::Text("プレイヤー〇？、モデル、アニメーションは仮");
	ImGui::Text("タイトル、リザルト×");
	ImGui::Text("ボスの挙動をここから全力でつくります");
	ImGui::SetWindowFontScale(1.0f);
	ImGui::End();
#endif
}

void GameScene::RegisterGlobalVariables() {
	Player::RegisterGlobalVariables();
	Boss::RegisterGlobalVariables();
}

void GameScene::ApplyGlobalVariables() {
	Player::ApplyGlobalVariables();
	Boss::ApplyGlobalVariables();
}

void GameScene::ResolveCollisions() {
	collisionManager_.ClearColliders();
	collisionManager_.AddColliders(player_->GetColliderPtr());
	collisionManager_.AddColliders(player_->GetAttackColliderPtr());
	for (Collider* collider : boss_->GetKomaColliders()) {
		collisionManager_.AddColliders(collider);
	}
	collisionManager_.AddColliders(boss_->GetHeadCollider());
	collisionManager_.AddColliders(boss_->GetBlockingCollider());

	collisionManager_.CheckAllCollisions();
	player_->PostUpdate();
}

// ============================================================
// フィールド境界
// ============================================================

void GameScene::KeepPlayerInsideArena() {
	player_->ConstrainToCircle(arenaCenter_, arenaRadius_);
}

void GameScene::DrawArenaBoundary() const {
#ifdef _DEBUG
	constexpr uint32_t kSegmentCount = 32;
	constexpr float kDrawHeight = 0.03f;
	constexpr Vector4 kColor = { 0.2f, 0.8f, 1.0f, 1.0f };

	for (uint32_t i = 0; i < kSegmentCount; ++i) {
		const float beginAngle = (2.0f * std::numbers::pi_v<float> * static_cast<float>(i)) / kSegmentCount;
		const float endAngle = (2.0f * std::numbers::pi_v<float> * static_cast<float>(i + 1)) / kSegmentCount;
		const Vector3 begin = arenaCenter_ + Vector3(std::cos(beginAngle) * arenaRadius_, kDrawHeight, std::sin(beginAngle) * arenaRadius_);
		const Vector3 end = arenaCenter_ + Vector3(std::cos(endAngle) * arenaRadius_, kDrawHeight, std::sin(endAngle) * arenaRadius_);
		DrawLine(begin, end, kColor);
	}
#endif
}
