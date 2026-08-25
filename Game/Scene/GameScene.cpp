#include "GameScene.h"
#include "ResultScene.h"
#include "TitleScene.h"
#include <algorithm>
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
	InitializeKomaHitEffect();
	gameOverOverlaySprite_.texture_ = TextureLoad("resources/Textures/gameOverKari.png");
	gameOverOverlaySprite_.material_.psoName = "Transparent";

	playerBodyModel_ = ModelLoad("resources/Models/PlayerParts/float_Body.obj");
	playerHeadModel_ = ModelLoad("resources/Models/PlayerParts/float_Head.obj");
	playerArmLModel_ = ModelLoad("resources/Models/PlayerParts/float_L_arm.obj");
	playerArmRModel_ = ModelLoad("resources/Models/PlayerParts/float_R_arm.obj");
	playerWeaponModel_ = ModelLoad("resources/Models/Weapon/PlayerWeapon.obj");
	bossKomaModel_ = ModelLoad("resources/Models/Boss/koma.obj");
	bossKomaHeadModel_ = ModelLoad("resources/Models/Boss/komaHead.obj");
	shockWaveModel_ = ModelLoad("resources/Models/Cylinder/Cylinder.obj");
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
	boss_->SetPlayerTransform(&player_->GetWorldTransform());
	const auto lockOnTargets = boss_->GetLockOnTargets();
	lockOn_->SetTargets(std::vector<const Transform*>(lockOnTargets.begin(), lockOnTargets.end()));
}

void GameScene::Update() {
#ifdef _DEBUG
	NemoEngine::GetGlobalVariables()->Update();
#endif // _DEBUG
	ApplyGlobalVariables();

	if (isGameOver_) {
		UpdateGameOver();
		return;
	}
	if (hitStopTimer_ > 0.0f) {
		followCamera_.SetHitStop(true);
		hitStopTimer_ = (std::max)(0.0f, hitStopTimer_ - GetDeltaTime());
		return;
	}
	followCamera_.SetHitStop(false);

	lockOn_->Update(followCamera_);
	player_->Update();
#ifdef _DEBUG
	if (IsKeyTrigger(DIK_H)) {
		player_->TakeDamage(20);
	}
#endif // _DEBUG
	if (player_->IsDead()) {
		StartGameOver();
		return;
	}
	followCamera_.SetMoveDirection(player_->GetMoveDirection(), player_->IsMoving());
	KeepPlayerInsideArena();
	boss_->SetArenaBoundary(arenaCenter_, arenaRadius_);
	boss_->Update();
	Vector3 shockWavePosition;
	if (boss_->ConsumeShockWaveRequest(shockWavePosition)) {
		auto shockWave = std::make_unique<ShockWave>();
		shockWave->Initialize(shockWaveModel_, shockWavePosition);
		shockWaves_.push_back(std::move(shockWave));
	}
	for (const std::unique_ptr<ShockWave>& shockWave : shockWaves_) {
		shockWave->Update();
	}
	std::erase_if(shockWaves_, [](const std::unique_ptr<ShockWave>& shockWave) {
		return shockWave->IsFinished();
	});
	followCamera_.SetCollisionObstacles({ boss_->GetBlockingCollider() });
	if (boss_->ConsumeAttackHit()) {
		StartHitStop();
	}
	const bool isKomaSpawnImpact = boss_->ConsumeKomaSpawnImpact();
	if (isKomaSpawnImpact || boss_->ConsumeHeadFallImpact()) {
		followCamera_.StartShake(komaSpawnShakeDuration_, komaSpawnShakeAmplitude_, 30.0f);
	}
	Vector3 hitEffectPosition;
	Vector3 hitEffectDirection;
	if (boss_->ConsumeKomaHitEffect(hitEffectPosition, hitEffectDirection)) {
		EmitKomaHitEffect(hitEffectPosition, hitEffectDirection);
	}
	komaHitEffect_.Update();
	const auto lockOnTargets = boss_->GetLockOnTargets();
	lockOn_->SetTargets(std::vector<const Transform*>(lockOnTargets.begin(), lockOnTargets.end()));
	if (isKomaSpawnImpact) {
		lockOn_->LockTarget(lockOnTargets[1]);
	}

	// デバッグ用の終了条件。本来はBossの弱点HPとPlayerのHPで切り替える。
#ifdef _DEBUG
	if (IsKeyTrigger(DIK_C)) {
		ChangeScene(std::make_unique<ResultScene>());
	}

	if (IsKeyTrigger(DIK_G)) {
		StartGameOver();
	}
#endif // _DEBUG

#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: GameScene");
	ImGui::Text("[Debug] C: Clear / G: Game Over / H: Damage 20");
	if (ImGui::DragFloat("Hit Stop Duration", &kHitStopDuration, 0.001f, 0.0f, 0.3f)) {
		GetGlobalVariables()->SetValue(className, "HitStopDuration", kHitStopDuration);
	}
	ImGui::Text("Q / Right Stick Press: Lock-on / Unlock");
	ImGui::Text("Right Stick Up / Down: Swap target");
	ImGui::SeparatorText("Arena");
	ImGui::DragFloat3("Arena Center", &arenaCenter_.x, 0.1f);
	ImGui::DragFloat("Arena Radius", &arenaRadius_, 0.1f, 1.0f, 100.0f);
	ImGui::SeparatorText("Koma Spawn Shake");
	ImGui::DragFloat("Shake Duration", &komaSpawnShakeDuration_, 0.01f, 0.0f, 1.0f);
	ImGui::DragFloat3("Shake Amplitude", &komaSpawnShakeAmplitude_.x, 0.01f, 0.0f, 1.0f);
	ImGui::End();
#endif
}

void GameScene::PostUpdate() {
	if (isGameOver_) {
		return;
	}

	player_->PostUpdate();
	boss_->PostUpdate();
	if (hitStopTimer_ > 0.0f) {
		return;
	}
	ResolveCollisions();
}

void GameScene::Draw() {
	AxisDraw();
	skyDome_->Draw();
	ground_->Draw();
	player_->Draw();
	boss_->Draw();
	for (const std::unique_ptr<ShockWave>& shockWave : shockWaves_) {
		shockWave->Draw();
	}
	komaHitEffect_.Draw(*GetActiveCamera());
	collisionManager_.DebugDraw();
	DrawArenaBoundary();
	if (!isGameOver_) {
		reticle_.Draw(*lockOn_, followCamera_);
	}
	DrawGameOver();
}

void GameScene::RegisterGlobalVariables() {
	Player::RegisterGlobalVariables();
	Boss::RegisterGlobalVariables();
	ShockWave::RegisterGlobalVariables();
	GetGlobalVariables()->CreatGroup(className);
	GetGlobalVariables()->AddItem(className, "GameOverFadeDuration", kGameOverFadeDuration);
	GetGlobalVariables()->AddItem(className, "GameOverMaxAlpha", kGameOverMaxAlpha);
	GetGlobalVariables()->AddItem(className, "DeathGameOverDelay", kDeathGameOverDelay);
	GetGlobalVariables()->AddItem(className, "HitStopDuration", kHitStopDuration);
}

void GameScene::ApplyGlobalVariables() {
	Player::ApplyGlobalVariables();
	Boss::ApplyGlobalVariables();
	ShockWave::ApplyGlobalVariables();
	kGameOverFadeDuration = GetGlobalVariables()->GetValue<float>(className, "GameOverFadeDuration");
	kGameOverMaxAlpha = GetGlobalVariables()->GetValue<float>(className, "GameOverMaxAlpha");
	kDeathGameOverDelay = GetGlobalVariables()->GetValue<float>(className, "DeathGameOverDelay");
	kHitStopDuration = GetGlobalVariables()->GetValue<float>(className, "HitStopDuration");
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
	collisionManager_.AddColliders(boss_->GetFistCollider());
	for (const std::unique_ptr<ShockWave>& shockWave : shockWaves_) {
		collisionManager_.AddColliders(shockWave->GetCollider());
	}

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

// ============================================================
// コマ命中エフェクト
// ============================================================

void GameScene::InitializeKomaHitEffect() {
	komaHitEffect_.Initialize("resources/white1x1.png");
}

void GameScene::EmitKomaHitEffect(const Vector3& position, const Vector3& direction) {
	constexpr uint32_t kParticleCount = 12;
	constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;

	for (uint32_t i = 0; i < kParticleCount; ++i) {
		const float angle = kTwoPi * static_cast<float>(i) / static_cast<float>(kParticleCount);
		const Vector3 spread = { std::cos(angle), 0.25f + static_cast<float>(i % 3) * 0.18f, std::sin(angle) };

		ParticleData particle;
		particle.position = position;
		particle.velocity = direction * 5.0f + spread * (2.5f + static_cast<float>(i % 4) * 0.5f);
		particle.acceleration = { 0.0f, -8.0f, 0.0f };
		particle.color = { 1.0f, 0.85f, 0.2f, 1.0f };
		particle.scale = 0.12f + static_cast<float>(i % 3) * 0.05f;
		particle.scaleVelocity = -0.25f;
		particle.lifeTime = 0.18f + static_cast<float>(i % 4) * 0.03f;
		komaHitEffect_.Emit(particle);
	}
}

// ============================================================
// ヒットストップ
// ============================================================

void GameScene::StartHitStop() {
	hitStopTimer_ = (std::max)(hitStopTimer_, kHitStopDuration);
	followCamera_.SetHitStop(true);
}

// ============================================================
// ゲームオーバー
// ============================================================

void GameScene::StartGameOver() {
	isGameOver_ = true;
	gameOverFadeTime_ = 0.0f;
	deathGameOverWaitTime_ = 0.0f;
}

void GameScene::UpdateGameOver() {
	if (player_->IsDead() && !player_->IsDeathMotionFinished()) {
		player_->Update();
		player_->PostUpdate();
		return;
	}
	if (player_->IsDead() && deathGameOverWaitTime_ < kDeathGameOverDelay) {
		deathGameOverWaitTime_ += GetDeltaTime();
		return;
	}

	gameOverFadeTime_ += GetDeltaTime();

	if (IsKeyTrigger(DIK_R)) {
		ChangeScene(std::make_unique<GameScene>());
	}
	if (IsKeyTrigger(DIK_RETURN)) {
		ChangeScene(std::make_unique<TitleScene>());
	}

#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Game Over: R Retry / Enter Title");
	ImGui::End();
#endif
}

void GameScene::DrawGameOver() {
	if (!isGameOver_) {
		return;
	}

	const float fadeDuration = (std::max)(kGameOverFadeDuration, 0.01f);
	const float maxAlpha = std::clamp(kGameOverMaxAlpha, 0.0f, 1.0f);
	const float alpha = (std::min)(gameOverFadeTime_ / fadeDuration, maxAlpha);
	gameOverOverlaySprite_.material_.color = { 1.0f, 1.0f, 1.0f, alpha };
	const Transform2D overlayTransform = {
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	DrawSprite(gameOverOverlaySprite_, overlayTransform);
}
