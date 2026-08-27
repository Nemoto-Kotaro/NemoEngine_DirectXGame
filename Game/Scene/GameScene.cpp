#include "GameScene.h"
#include "ResultScene.h"
#include "TitleScene.h"
#include "Engine/Utility/Easing/Easing.h"
#include <algorithm>
#include <numbers>

using namespace NemoEngine;

void GameScene::Initialize() {
	RegisterGlobalVariables();

	//=============ステージとカメラ=============
	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize();
	ground_ = std::make_unique<Ground>();
	ground_->Initialize();

	Vector2 resolution = GetResolution();
	followCamera_.Initialize(resolution.x, resolution.y);
	SetActiveCamera(&followCamera_);

	//=============ゲームUIと演出=============
	lockOn_ = std::make_unique<LockOn>();
	lockOn_->Initialize();
	reticle_.Initialize();
	followCamera_.SetLockOn(lockOn_.get());
	InitializeKomaHitEffect();
	InitializeDefeatStarEffect();
	gameOverOverlaySprite_.texture_ = TextureLoad("resources/Textures/gameOverKari.png");
	gameOverOverlaySprite_.material_.psoName = "Transparent";
	battleStartFlashSprite_.texture_ = GetWhiteTexture1x1();
	battleStartFlashSprite_.material_.psoName = "Transparent";
	battleStartFlashSprite_.material_.enableLighting = false;
	battleStartCutInSprite_.texture_ = TextureLoad("resources/Textures/titleKari.png");
	battleStartCutInSprite_.material_.psoName = "Transparent";
	battleStartCutInSprite_.material_.enableLighting = false;

	//=============使用モデルの読み込み=============
	playerModel_ = ModelLoad("resources/Models/PlayerParts/Player.obj");
	playerHandModel_ = ModelLoad("resources/Models/PlayerParts/PlayerHand.obj");
	playerWeaponModel_ = ModelLoad("resources/Models/Weapon/PlayerWeapon.obj");
	bossKomaModel_ = ModelLoad("resources/Models/Boss/koma.obj");
	bossKomaHeadModel_ = ModelLoad("resources/Models/Boss/komaHead.obj");
	bossLeftHandModel_ = ModelLoad("resources/Models/Boss/leftHand.obj");
	bossRightHandModel_ = ModelLoad("resources/Models/Boss/rightHand.obj");
	shockWaveModel_ = ModelLoad("resources/Models/Cylinder/Cylinder.obj");
	std::map<std::string, Model*> playerModels;
	playerModels["Player"] = &playerModel_;
	playerModels["Hand_L"] = &playerHandModel_;
	playerModels["Hand_R"] = &playerHandModel_;
	playerModels["Weapon"] = &playerWeaponModel_;

	//=============プレイヤーと追従カメラ設定=============
	player_ = std::make_unique<Player>();
	player_->Initialize(playerModels);
	player_->SetCameraTransform(&followCamera_.GetTransform());
	followCamera_.SetTarget(&player_->GetWorldTransform());
	followCamera_.SetCollisionTargetCollider(player_->GetTerrainColliderPtr());
	followCamera_.SnapToIdealTransform();

	//=============ボスとロックオン候補=============
	boss_ = std::make_unique<Boss>();
	std::map<std::string, Model*> bossModels;
	bossModels["Koma"] = &bossKomaModel_;
	bossModels["KomaHead"] = &bossKomaHeadModel_;
	bossModels["LeftHand"] = &bossLeftHandModel_;
	bossModels["RightHand"] = &bossRightHandModel_;
	boss_->Initialize(bossModels);
	boss_->SetPlayerTransform(&player_->GetWorldTransform());
	const auto lockOnTargets = boss_->GetLockOnTargets();
	lockOn_->SetTargets(std::vector<LockOnTarget>(lockOnTargets.begin(), lockOnTargets.end()));
}

void GameScene::Update() {
	//=============調整値の反映=============
#ifdef _DEBUG
	NemoEngine::GetGlobalVariables()->Update();
#endif // _DEBUG
	ApplyGlobalVariables();
	//=============ゲームオーバーとヒットストップ=============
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

	//=============プレイヤーとボスの進行=============
	const bool isBattleIntroActive = boss_->IsBattleIntroActive();
	player_->SetInputEnabled(!isBattleIntroActive);
	if (!isBattleIntroActive) {
		lockOn_->Update(followCamera_);
	} else {
		followCamera_.SetMoveDirection({}, false);
	}

	// 演出中も吹き飛ばしと既に始まったモーションは進め、操作入力だけを止める。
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

	if (!boss_->IsBattleIntroActive()) {
		followCamera_.SetMoveDirection(player_->GetMoveDirection(), player_->IsMoving());
	}

	KeepPlayerInsideArena();
	boss_->SetArenaBoundary(arenaCenter_, arenaRadius_);
	boss_->Update();
	if (boss_->IsBattleStartWaiting()) {
		battleStartCutInTimer_ += GetDeltaTime();
		const bool isBattleStartTriggered = !isBattleStartCutInExiting_ && battleStartCutInTimer_ >= kBattleStartInputWaitTime &&
			(IsKeyTrigger(DIK_RETURN) || IsKeyTrigger(DIK_SPACE) || IsPadTrigger(PadButton::A) || IsPadTrigger(PadButton::Start));
		if (isBattleStartTriggered) {
			isBattleStartCutInExiting_ = true;
			battleStartCutInExitTimer_ = 0.0f;
		}

		if (isBattleStartCutInExiting_) {
			battleStartCutInExitTimer_ += GetDeltaTime();
			if (battleStartCutInExitTimer_ >= kBattleStartCutInExitTime) {
				boss_->StartBattle();
				isBattleStartCutInExiting_ = false;
			}

		}

	} else if (!boss_->IsBattleIntroActive()) {
		battleStartCutInTimer_ = 0.0f;
		battleStartCutInExitTimer_ = 0.0f;
	}

	//=============初回起動演出中のカメラ=============
	if (boss_->IsBattleIntroActive()) {
		const auto introTargets = boss_->GetLockOnTargets();
		if (introTargets[1].transform) {
			if (!isBossIntroCameraActive_) {
				lockOn_->LockTarget(introTargets[1].transform);
				isBossIntroCameraActive_ = true;
			}

			const Vector3 cameraToBoss = introTargets[1].transform->translate - followCamera_.GetTransform().translate;
			if (Vector3Math::LengthSq(cameraToBoss) > 0.0001f) {
				followCamera_.SetFixedDirection(QuaternionMath::LookRotation(cameraToBoss, { 0.0f, 1.0f, 0.0f }));
			}

		}

	} else if (isBossIntroCameraActive_) {
		followCamera_.SetDirectionFixed(false);
		isBossIntroCameraActive_ = false;
	}

	//=============討伐演出中のカメラ制御=============
	if (boss_->IsFinalLaunchActive()) {
		lockOn_->Unlock();
		if (boss_->IsFinalLaunchCameraActive()) {
			// 頭が画面から消えるまでは、飛んでいく方向を見続ける。
			Vector3 launchDirection = boss_->GetFinalLaunchDirection();
			launchDirection.y = 0.12f;
			followCamera_.SetFixedDirection(QuaternionMath::LookRotation(launchDirection, { 0.0f, 1.0f, 0.0f }));
		} else {
			// 星の演出後はプレイヤーを向く通常カメラへ戻してから遷移する。
			followCamera_.SetDirectionFixed(false);
		}

	}

	//=============ボス演出と討伐遷移=============
	Vector3 defeatStarPosition;
	if (boss_->ConsumeDefeatStarEffect(defeatStarPosition)) {
		EmitDefeatStarEffect(defeatStarPosition);
	}

	if (boss_->ConsumeDefeatRequest()) {
		ChangeScene(std::make_unique<ResultScene>());
		return;
	}

	//=============ボスの叩きつけ通知=============
	Vector3 headSlamPosition;
	if (boss_->ConsumeHeadSlamImpact(headSlamPosition)) {
		Vector3 knockbackDirection = player_->GetWorldTransform().translate - headSlamPosition;
		knockbackDirection.y = 0.0f;
		const float knockbackRange = boss_->GetHeadSlamKnockbackRadius();
		if (Vector3Math::LengthSq(knockbackDirection) <= knockbackRange * knockbackRange) {
			player_->ApplyKnockback(knockbackDirection, boss_->GetHeadSlamKnockbackSpeed(), boss_->GetHeadSlamKnockbackAngle());
		}

	}

	//=============衝撃波の生成と被弾判定=============
	Vector3 shockWavePosition;
	if (boss_->ConsumeShockWaveRequest(shockWavePosition)) {
		auto shockWave = std::make_unique<ShockWave>();
		shockWave->Initialize(shockWaveModel_, shockWavePosition);
		shockWaves_.push_back(std::move(shockWave));
	}

	for (const std::unique_ptr<ShockWave>& shockWave : shockWaves_) {
		shockWave->Update();
		const Vector3 hitPosition = player_->GetHitColliderPtr()->GetWorldSphere().center;
		if (shockWave->CheckPassHit(player_.get(), hitPosition, player_->IsGrounded())) {
			player_->TakeDamage(shockWave->GetDamage());
		}

	}

	std::erase_if(shockWaves_, [](const std::unique_ptr<ShockWave>& shockWave) {
		return shockWave->IsFinished();
	});

	//=============命中演出とロックオン候補の更新=============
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
	defeatStarEffect_.Update();
	const bool wasLockedBeforeTargetRefresh = lockOn_->ExistTarget();
	const auto lockOnTargets = boss_->GetLockOnTargets();
	lockOn_->SetTargets(std::vector<LockOnTarget>(lockOnTargets.begin(), lockOnTargets.end()));
	if (wasLockedBeforeTargetRefresh && !lockOn_->ExistTarget()) {
		// 最下段を飛ばして対象が消えた時だけ、次の最下段、なければ頭へ引き継ぐ。
		const Transform* nextTarget = lockOnTargets[0].transform ? lockOnTargets[0].transform : lockOnTargets[1].transform;
		lockOn_->LockTarget(nextTarget);
	}

	if (isKomaSpawnImpact) {
		lockOn_->LockTarget(lockOnTargets[1].transform);
	}

	//=============デバッグ操作=============
#ifdef _DEBUG
	if (IsKeyTrigger(DIK_C)) {
		ChangeScene(std::make_unique<ResultScene>());
	}

	if (IsKeyTrigger(DIK_G)) {
		StartGameOver();
	}

#endif // _DEBUG

#ifdef USE_IMGUI
	//=============ゲームシーン調整UI=============
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: GameScene");
	ImGui::Text("[Debug] C: Clear / G: Game Over / H: Damage 20");
	if (ImGui::DragFloat("Hit Stop Duration", &kHitStopDuration, 0.001f)) {
		GetGlobalVariables()->SetValue(className, "HitStopDuration", kHitStopDuration);
	}

	ImGui::Text("Q / Right Stick Press: Lock-on / Unlock");
	ImGui::Text("Right Stick Up / Down: Swap target");
	ImGui::SeparatorText("Arena");
	ImGui::DragFloat3("Arena Center", &arenaCenter_.x, 0.1f);
	ImGui::DragFloat("Arena Radius", &arenaRadius_, 0.1f);
	ImGui::SeparatorText("Koma Spawn Shake");
	ImGui::DragFloat("Shake Duration", &komaSpawnShakeDuration_, 0.01f);
	ImGui::DragFloat3("Shake Amplitude", &komaSpawnShakeAmplitude_.x, 0.01f);
	if (ImGui::DragFloat("カットイン明滅時間", &kBattleStartFlashDuration, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "BattleStartFlashDuration", kBattleStartFlashDuration);
	}

	if (ImGui::DragFloat("カットイン明滅の濃さ", &kBattleStartFlashMaxAlpha, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "BattleStartFlashMaxAlpha", kBattleStartFlashMaxAlpha);
	}

	if (ImGui::DragInt("カットイン明滅回数", &kBattleStartFlashCount, 1.0f)) {
		GetGlobalVariables()->SetValue(className, "BattleStartFlashCount", kBattleStartFlashCount);
	}

	if (ImGui::DragFloat("カットイン退出時間", &kBattleStartCutInExitTime, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "BattleStartCutInExitTime", kBattleStartCutInExitTime);
	}

	ImGui::End();
#endif
}

void GameScene::PostUpdate() {
	//=============Transform更新と衝突判定=============
	if (isGameOver_) {
		return;
	}

	player_->PostUpdate();
	boss_->PostUpdate();
	if (boss_->IsBattleIntroActive()) {
		return;
	}

	if (hitStopTimer_ > 0.0f) {
		return;
	}

	ResolveCollisions();
}

void GameScene::Draw() {
	//=============ステージとキャラクター=============
	AxisDraw();
	skyDome_->Draw();
	ground_->Draw();
	player_->Draw();
	boss_->Draw();
	for (const std::unique_ptr<ShockWave>& shockWave : shockWaves_) {
		shockWave->Draw();
	}

	//=============演出とデバッグ表示=============
	komaHitEffect_.Draw(*GetActiveCamera());
	defeatStarEffect_.Draw(*GetActiveCamera());
	collisionManager_.DebugDraw();
	DrawArenaBoundary();

	//=============ロックオンUIとゲームオーバー=============
	if (!isGameOver_) {
		if (!boss_->IsBattleIntroActive()) {
			reticle_.Draw(*lockOn_, followCamera_);
		}

	}

	DrawBattleStartCutIn();
	DrawBattleStartFlash();
	DrawGameOver();
}

void GameScene::RegisterGlobalVariables() {
	//=============各ゲーム要素の調整値を登録=============
	Player::RegisterGlobalVariables();
	Boss::RegisterGlobalVariables();
	ShockWave::RegisterGlobalVariables();
	GetGlobalVariables()->CreatGroup(className);
	GetGlobalVariables()->AddItem(className, "GameOverFadeDuration", kGameOverFadeDuration);
	GetGlobalVariables()->AddItem(className, "GameOverMaxAlpha", kGameOverMaxAlpha);
	GetGlobalVariables()->AddItem(className, "DeathGameOverDelay", kDeathGameOverDelay);
	GetGlobalVariables()->AddItem(className, "HitStopDuration", kHitStopDuration);
	GetGlobalVariables()->AddItem(className, "BattleStartFlashDuration", kBattleStartFlashDuration);
	GetGlobalVariables()->AddItem(className, "BattleStartFlashMaxAlpha", kBattleStartFlashMaxAlpha);
	GetGlobalVariables()->AddItem(className, "BattleStartFlashCount", kBattleStartFlashCount);
	GetGlobalVariables()->AddItem(className, "BattleStartCutInExitTime", kBattleStartCutInExitTime);
}

void GameScene::ApplyGlobalVariables() {
	//=============各ゲーム要素の調整値を反映=============
	Player::ApplyGlobalVariables();
	Boss::ApplyGlobalVariables();
	ShockWave::ApplyGlobalVariables();
	kGameOverFadeDuration = GetGlobalVariables()->GetValue<float>(className, "GameOverFadeDuration");
	kGameOverMaxAlpha = GetGlobalVariables()->GetValue<float>(className, "GameOverMaxAlpha");
	kDeathGameOverDelay = GetGlobalVariables()->GetValue<float>(className, "DeathGameOverDelay");
	kHitStopDuration = GetGlobalVariables()->GetValue<float>(className, "HitStopDuration");
	kBattleStartFlashDuration = GetGlobalVariables()->GetValue<float>(className, "BattleStartFlashDuration");
	kBattleStartFlashMaxAlpha = GetGlobalVariables()->GetValue<float>(className, "BattleStartFlashMaxAlpha");
	kBattleStartFlashCount = GetGlobalVariables()->GetValue<int32_t>(className, "BattleStartFlashCount");
	kBattleStartCutInExitTime = GetGlobalVariables()->GetValue<float>(className, "BattleStartCutInExitTime");
}

void GameScene::ResolveCollisions() {
	//=============当たり判定対象の収集=============
	collisionManager_.ClearColliders();
	collisionManager_.AddColliders(player_->GetTerrainColliderPtr());
	collisionManager_.AddColliders(player_->GetHitColliderPtr());
	collisionManager_.AddColliders(player_->GetAttackColliderPtr());
	for (Collider* collider : boss_->GetKomaColliders()) {
		collisionManager_.AddColliders(collider);
	}

	collisionManager_.AddColliders(boss_->GetHeadCollider());
	collisionManager_.AddColliders(boss_->GetBlockingCollider());
	for (Collider* collider : boss_->GetFistColliders()) {
		collisionManager_.AddColliders(collider);
	}

	for (Collider* collider : boss_->GetHandBodyColliders()) {
		collisionManager_.AddColliders(collider);
	}

	//=============衝突判定と押し出し反映=============
	collisionManager_.CheckAllCollisions();
	player_->PostUpdate();
}

//=============フィールド境界=============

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

//=============コマ命中エフェクト=============

void GameScene::InitializeKomaHitEffect() {
	komaHitEffect_.Initialize("resources/white1x1.png");
}

void GameScene::InitializeDefeatStarEffect() {
	defeatStarEffect_.Initialize("resources/Textures/star.png");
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

void GameScene::EmitDefeatStarEffect(const Vector3& position) {
	ParticleData particle;
	particle.position = position;
	particle.color = { 1.0f, 0.82f, 0.18f, 1.0f };
	// 拡大させず、最初から大きく一瞬だけ見せて「キラーン」の瞬間感を作る。
	particle.scale = 0.7f;
	particle.scaleVelocity = 3.5f;
	particle.lifeTime = 0.22f;
	defeatStarEffect_.Emit(particle);
}

void GameScene::DrawBattleStartFlash() {
	if (!boss_->IsBattleStartWaiting() || isBattleStartCutInExiting_ || battleStartCutInTimer_ > kBattleStartFlashDuration) {
		return;
	}

	const float duration = (std::max)(kBattleStartFlashDuration, 0.01f);
	const float progress = std::clamp(battleStartCutInTimer_ / duration, 0.0f, 1.0f);
	const float flashCount = static_cast<float>((std::max)(kBattleStartFlashCount, 1));
	const float pulse = 0.5f + 0.5f * std::cos(progress * 2.0f * std::numbers::pi_v<float> * flashCount);
	const float alpha = pulse * (1.0f - progress) * std::clamp(kBattleStartFlashMaxAlpha, 0.0f, 1.0f);
	battleStartFlashSprite_.material_.color = { 1.0f, 1.0f, 1.0f, alpha };
	const Transform2D flashTransform = {
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	DrawSprite(battleStartFlashSprite_, flashTransform);
}

void GameScene::DrawBattleStartCutIn() {
	if (!boss_->IsBattleStartWaiting()) {
		return;
	}

	// 仮画像を横から素早く入れ、戦闘開始待ちのカットインとして表示する。
	const float entryT = std::clamp(battleStartCutInTimer_ / 0.18f, 0.0f, 1.0f);
	const float easeOut = Ease::OutCubic(entryT);
	battleStartCutInSprite_.material_.color = { 1.0f, 1.0f, 1.0f, entryT };
	float positionX = std::lerp(-360.0f, 640.0f, easeOut);
	if (isBattleStartCutInExiting_) {
		const float exitT = std::clamp(battleStartCutInExitTimer_ / (std::max)(kBattleStartCutInExitTime, 0.01f), 0.0f, 1.0f);
		const float easeIn = Ease::InQuad(exitT);
		positionX = std::lerp(640.0f, 1640.0f, easeIn);
	}

	const Transform2D cutInTransform = {
		.scale{720.0f, 405.0f},
		.rotation{0.0f},
		.position{positionX, 360.0f},
	};
	DrawSprite(battleStartCutInSprite_, cutInTransform);
}

//=============ヒットストップ=============

void GameScene::StartHitStop() {
	hitStopTimer_ = (std::max)(hitStopTimer_, kHitStopDuration);
	followCamera_.SetHitStop(true);
}

//=============ゲームオーバー=============

void GameScene::StartGameOver() {
	isGameOver_ = true;
	gameOverFadeTime_ = 0.0f;
	deathGameOverWaitTime_ = 0.0f;
	boss_->StartGameOverBehavior();
}

void GameScene::UpdateGameOver() {
	UpdateGameOverBackground();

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

	//=============ゲームオーバー後の画面遷移入力=============
	const bool isRetryTriggered = IsKeyTrigger(DIK_R) || IsPadTrigger(PadButton::A) || IsPadTrigger(PadButton::X);
	if (isRetryTriggered) {
		ChangeScene(std::make_unique<GameScene>());
	}

	const bool isTitleTriggered = IsKeyTrigger(DIK_RETURN) || IsKeyTrigger(DIK_ESCAPE) || IsPadTrigger(PadButton::B);
	if (isTitleTriggered) {
		ChangeScene(std::make_unique<TitleScene>());
	}

#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Retry: R / Pad A or X");
	ImGui::Text("Title: Enter / Esc / Pad B");
	ImGui::End();
#endif
}

void GameScene::UpdateGameOverBackground() {
	//=============ゲームオーバー中の背景更新=============
	// プレイヤー入力と衝突判定は止め、ボスと画面内の演出だけを進める。
	followCamera_.SetHitStop(false);
	followCamera_.SetMoveDirection({}, false);
	boss_->SetArenaBoundary(arenaCenter_, arenaRadius_);
	boss_->Update();
	boss_->PostUpdate();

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

	const bool isKomaSpawnImpact = boss_->ConsumeKomaSpawnImpact();
	if (isKomaSpawnImpact || boss_->ConsumeHeadFallImpact()) {
		followCamera_.StartShake(komaSpawnShakeDuration_, komaSpawnShakeAmplitude_, 30.0f);
	}

	Vector3 unusedSlamPosition;
	boss_->ConsumeHeadSlamImpact(unusedSlamPosition);
	boss_->ConsumeAttackHit();

	Vector3 hitEffectPosition;
	Vector3 hitEffectDirection;
	if (boss_->ConsumeKomaHitEffect(hitEffectPosition, hitEffectDirection)) {
		EmitKomaHitEffect(hitEffectPosition, hitEffectDirection);
	}

	Vector3 defeatStarPosition;
	if (boss_->ConsumeDefeatStarEffect(defeatStarPosition)) {
		EmitDefeatStarEffect(defeatStarPosition);
	}

	komaHitEffect_.Update();
	defeatStarEffect_.Update();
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
