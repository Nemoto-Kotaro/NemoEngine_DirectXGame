#include "GameScene.h"
#include "ResultScene.h"
#include "TitleScene.h"
#include "Game/Initialize/InitializeGame.h"
#include "Engine/Utility/Easing/Easing.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

using namespace NemoEngine;

GameScene::~GameScene() {
	if (bgmInstance_) {
		bgmInstance_->Stop();
	}

}

void GameScene::Initialize() {
	RegisterGlobalVariables();
	bgm_ = &LoadGameSound("resources/Sounds/battleBGM.mp3");
	enterSe_ = &LoadGameSound("resources/Sounds/Enter.mp3");
	backTitleSe_ = &LoadGameSound("resources/Sounds/BackTitle.mp3");
	cutInSe_ = &LoadGameSound("resources/Sounds/CutIn.mp3");
	starSe_ = &LoadGameSound("resources/Sounds/Star.mp3");
	gameOverSe_ = &LoadGameSound("resources/Sounds/GameOver.mp3");

	//=============ステージとカメラ=============
	clearSkyDome_ = std::make_unique<SkyDome>();
	clearSkyDome_->Initialize("resources/Models/SkySphere/skydemo.png", false, false);
	clearSkyDome_->SetScale(1.03f);
	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize("", true);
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
	gameOverOverlaySprite_.texture_ = TextureLoad("resources/Textures/black.png");
	gameOverOverlaySprite_.material_.psoName = "Transparent";
	gameOverOverlaySprite_.material_.enableLighting = false;
	gameOverMaSprite_.texture_ = TextureLoad("resources/Textures/GameOverMa.png");
	gameOverMaSprite_.material_.psoName = "Transparent";
	gameOverMaSprite_.material_.enableLighting = false;
	gameOverKeSprite_.texture_ = TextureLoad("resources/Textures/GameOverKe.png");
	gameOverKeSprite_.material_.psoName = "Transparent";
	gameOverKeSprite_.material_.enableLighting = false;
	gameOverKeyboardButtonSprite_.texture_ = TextureLoad("resources/Textures/GameOverKeybordButton.png");
	gameOverKeyboardButtonSprite_.material_.psoName = "Transparent";
	gameOverKeyboardButtonSprite_.material_.enableLighting = false;
	gameOverPadButtonSprite_.texture_ = TextureLoad("resources/Textures/GameOverPadButton.png");
	gameOverPadButtonSprite_.material_.psoName = "Transparent";
	gameOverPadButtonSprite_.material_.enableLighting = false;
	battleStartFlashSprite_.texture_ = GetWhiteTexture1x1();
	battleStartFlashSprite_.material_.psoName = "Transparent";
	battleStartFlashSprite_.material_.enableLighting = false;
	battleStartCutInSprite_.texture_ = TextureLoad("resources/Textures/cutIn.png");
	battleStartCutInSprite_.material_.psoName = "Transparent";
	battleStartCutInSprite_.material_.enableLighting = false;
	bossNameSprite_.texture_ = TextureLoad("resources/Textures/BossName.png");
	bossNameSprite_.material_.psoName = "Transparent";
	bossNameSprite_.material_.enableLighting = false;
	bossHpBarSprite_.texture_ = TextureLoad("resources/Textures/HPbar.png");
	bossHpBarSprite_.material_.psoName = "Transparent";
	bossHpBarSprite_.material_.enableLighting = false;
	for (size_t i = 0; i < bossHpSprites_.size(); ++i) {
		const std::string texturePath = "resources/Textures/HP" + std::to_string(i + 1) + ".png";
		bossHpSprites_[i].texture_ = TextureLoad(texturePath);
		bossHpSprites_[i].material_.psoName = "Transparent";
		bossHpSprites_[i].material_.enableLighting = false;
	}

	for (size_t i = 0; i < playerHpSprites_.size(); ++i) {
		const std::string texturePath = "resources/Textures/PHP" + std::to_string(i + 1) + ".png";
		playerHpSprites_[i].texture_ = TextureLoad(texturePath);
		playerHpSprites_[i].material_.psoName = "Transparent";
		playerHpSprites_[i].material_.enableLighting = false;
	}

	keyboardOperationSprite_.texture_ = TextureLoad("resources/Textures/UIKeybord.png");
	keyboardOperationSprite_.material_.psoName = "Transparent";
	keyboardOperationSprite_.material_.enableLighting = false;
	padOperationSprite_.texture_ = TextureLoad("resources/Textures/PadUI.png");
	padOperationSprite_.material_.psoName = "Transparent";
	padOperationSprite_.material_.enableLighting = false;

	//=============使用モデルの読み込み=============
	playerModel_ = LoadGameModel("resources/Models/PlayerParts/Player.obj");
	playerHandModel_ = LoadGameModel("resources/Models/PlayerParts/PlayerHand.obj");
	playerWeaponModel_ = LoadGameModel("resources/Models/Weapon/PlayerWeapon.obj");
	bossKomaModel_ = LoadGameModel("resources/Models/Boss/koma.obj");
	bossKomaHeadModel_ = LoadGameModel("resources/Models/Boss/komaHead.obj");
	bossLeftHandModel_ = LoadGameModel("resources/Models/Boss/leftHand.obj");
	bossRightHandModel_ = LoadGameModel("resources/Models/Boss/rightHand.obj");
	shockWaveModel_ = LoadGameModel("resources/Models/Cylinder/Cylinder.obj");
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
	// ボスの照準は、PostUpdate前でも現在位置を参照できるプレイヤーTransformを使う。
	boss_->SetPlayerTransform(&player_->GetCurrentTransform());
	const auto lockOnTargets = boss_->GetLockOnTargets();
	lockOn_->SetTargets(std::vector<LockOnTarget>(lockOnTargets.begin(), lockOnTargets.end()));
}

void GameScene::Update() {
	//=============調整値の反映=============
#ifdef _DEBUG
	NemoEngine::GetGlobalVariables()->Update();
#endif // _DEBUG
	ApplyGlobalVariables();

	//=============タイトルへ戻る入力=============
	if (IsKeyTrigger(DIK_ESCAPE)) {
		SoundPlay(*backTitleSe_, kBackTitleSeVolume, false);
		ChangeScene(std::make_unique<TitleScene>());
		return;
	}

	if (bgmInstance_) {
		bgmInstance_->SetVolume((std::max)(kBgmVolume, 0.0f));
	}

	UpdateSkyClearEffect();
	UpdateHud();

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
	const float playerSpeedMultiplier = boss_->IsWaitingForFinalHit() ? kFinalChasePlayerSpeedMultiplier : 1.0f;
	player_->SetMoveSpeedMultiplier(playerSpeedMultiplier);
	if (!isBattleIntroActive) {
		lockOn_->Update(followCamera_);
	} else {
		followCamera_.SetMoveDirection({}, false);
	}

	// 演出中も吹き飛ばしと既に始まったモーションは進め、操作入力だけを止める。
	player_->Update();
#ifdef _DEBUG
	if (IsKeyTrigger(DIK_H)) {
		player_->TakeDamage(1);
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
	if (!bgmInstance_ && (boss_->IsHandEntranceActive() || boss_->IsBattleStartWaiting())) {
		bgmInstance_.emplace(SoundPlay(*bgm_, (std::max)(kBgmVolume, 0.0f), true));
	}

	if (boss_->IsBattleStartWaiting()) {
		if (!isBattleStartCutInSePlayed_) {
			SoundPlay(*cutInSe_, kCutInSeVolume, false);
			isBattleStartCutInSePlayed_ = true;
		}

		battleStartCutInTimer_ += GetDeltaTime();
		const bool isBattleStartTriggered = !isBattleStartCutInExiting_ && battleStartCutInTimer_ >= kBattleStartInputWaitTime &&
			(IsKeyTrigger(DIK_RETURN) || IsKeyTrigger(DIK_SPACE) || IsPadTrigger(PadButton::A) || IsPadTrigger(PadButton::Start));
		if (isBattleStartTriggered) {
			SoundPlay(*enterSe_, kEnterSeVolume, false);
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
		SoundPlay(*starSe_, kStarSeVolume, false);
		EmitDefeatStarEffect(defeatStarPosition);
		isSkyClearFadeActive_ = true;
		skyClearFadeTimer_ = 0.0f;
	}

	if (boss_->ConsumeDefeatRequest()) {
		isDefeatTransitionPending_ = true;
	}

	const float skyEffectEndTime = (std::max)(kSkyClearFadeDelay, 0.0f) + (std::max)(kSkyClearFadeDuration, 0.01f);
	if (isDefeatTransitionPending_ && skyClearFadeTimer_ >= skyEffectEndTime) {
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
	ImGui::Text("[Debug] C: Clear / G: Game Over / H: Damage 1");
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
	if (ImGui::DragFloat("最終追撃時の移動速度倍率", &kFinalChasePlayerSpeedMultiplier, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "FinalChasePlayerSpeedMultiplier", kFinalChasePlayerSpeedMultiplier);
	}

	if (ImGui::DragFloat("戦闘BGM音量", &kBgmVolume, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "BgmVolume", kBgmVolume);
	}

	if (ImGui::CollapsingHeader("サウンド", ImGuiTreeNodeFlags_DefaultOpen)) {
		bool changed = ImGui::DragFloat("決定SE", &kEnterSeVolume, 0.01f);
		changed = ImGui::DragFloat("タイトルへ戻るSE", &kBackTitleSeVolume, 0.01f) || changed;
		changed = ImGui::DragFloat("カットインSE", &kCutInSeVolume, 0.01f) || changed;
		changed = ImGui::DragFloat("討伐の星SE", &kStarSeVolume, 0.01f) || changed;
		changed = ImGui::DragFloat("ゲームオーバー文字SE", &kGameOverSeVolume, 0.01f) || changed;
		if (changed) {
			GetGlobalVariables()->SetValue(className, "EnterSeVolume", kEnterSeVolume);
			GetGlobalVariables()->SetValue(className, "BackTitleSeVolume", kBackTitleSeVolume);
			GetGlobalVariables()->SetValue(className, "CutInSeVolume", kCutInSeVolume);
			GetGlobalVariables()->SetValue(className, "StarSeVolume", kStarSeVolume);
			GetGlobalVariables()->SetValue(className, "GameOverSeVolume", kGameOverSeVolume);
		}

	}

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

	if (ImGui::CollapsingHeader("討伐後の空演出")) {
		if (ImGui::DragFloat("空が変わり始めるまで", &kSkyClearFadeDelay, 0.01f)) {
			GetGlobalVariables()->SetValue(className, "SkyClearFadeDelay", kSkyClearFadeDelay);
		}

		if (ImGui::DragFloat("空の切り替え時間", &kSkyClearFadeDuration, 0.01f)) {
			GetGlobalVariables()->SetValue(className, "SkyClearFadeDuration", kSkyClearFadeDuration);
		}

	}

	if (ImGui::CollapsingHeader("戦闘HUD調整")) {
		ImGui::Text("ボスHP 実値: %d / 表示: %d", boss_->GetHealth(), displayedBossHealth_);
		if (ImGui::DragFloat("ボスUI出現時間", &kBossHudAppearTime, 0.01f)) {
			GetGlobalVariables()->SetValue(className, "BossHudAppearTime", kBossHudAppearTime);
		}

		if (ImGui::DragFloat("ボスUIスライド距離", &kBossHudSlideDistance, 1.0f)) {
			GetGlobalVariables()->SetValue(className, "BossHudSlideDistance", kBossHudSlideDistance);
		}

		if (ImGui::DragFloat("HP点滅時間", &kBossHpBlinkTime, 0.01f)) {
			GetGlobalVariables()->SetValue(className, "BossHpBlinkTime", kBossHpBlinkTime);
		}

		if (ImGui::DragFloat("HP点滅速度", &kBossHpBlinkFrequency, 0.1f)) {
			GetGlobalVariables()->SetValue(className, "BossHpBlinkFrequency", kBossHpBlinkFrequency);
		}

		if (ImGui::DragFloat3("ボスHP色倍率", &kBossHpColorMultiplier.x, 0.01f)) {
			GetGlobalVariables()->SetValue(className, "BossHpColorMultiplier", kBossHpColorMultiplier);
		}

		if (ImGui::DragFloat("操作UIが戻るまで", &kOperationUiIdleDelay, 0.01f)) {
			GetGlobalVariables()->SetValue(className, "OperationUiIdleDelay", kOperationUiIdleDelay);
		}

		if (ImGui::DragFloat("操作中の透明度", &kOperationUiActiveAlpha, 0.01f)) {
			GetGlobalVariables()->SetValue(className, "OperationUiActiveAlpha", kOperationUiActiveAlpha);
		}

		if (ImGui::DragFloat("操作UIフェード速度", &kOperationUiFadeSpeed, 0.1f)) {
			GetGlobalVariables()->SetValue(className, "OperationUiFadeSpeed", kOperationUiFadeSpeed);
		}

	}

	ImGui::SeparatorText("ゲームオーバー演出");
	if (ImGui::DragFloat("暗転時間", &kGameOverFadeDuration, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "GameOverFadeDuration", kGameOverFadeDuration);
	}

	if (ImGui::DragFloat("暗転の濃さ", &kGameOverMaxAlpha, 0.01f, 0.0f, 1.0f)) {
		GetGlobalVariables()->SetValue(className, "GameOverMaxAlpha", kGameOverMaxAlpha);
	}

	if (ImGui::DragFloat("負の表示開始", &kGameOverMaDelay, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "GameOverMaDelay", kGameOverMaDelay);
	}

	if (ImGui::DragFloat("けの表示開始", &kGameOverKeDelay, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "GameOverKeDelay", kGameOverKeDelay);
	}

	if (ImGui::DragFloat("文字の出現時間", &kGameOverLetterAppearTime, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "GameOverLetterAppearTime", kGameOverLetterAppearTime);
	}

	if (ImGui::DragFloat("ボタンの表示開始", &kGameOverButtonDelay, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "GameOverButtonDelay", kGameOverButtonDelay);
	}

	if (ImGui::DragFloat("ボタンの出現時間", &kGameOverButtonAppearTime, 0.01f)) {
		GetGlobalVariables()->SetValue(className, "GameOverButtonAppearTime", kGameOverButtonAppearTime);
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
	clearSkyDome_->Draw();
	skyDome_->Draw();
	ground_->Draw();
	player_->Draw();
	boss_->Draw();
	for (const std::unique_ptr<ShockWave>& shockWave : shockWaves_) {
		shockWave->Draw();
	}

	//=============演出とデバッグ表示=============
	komaHitEffect_.Draw(*GetActiveCamera());
	defeatStarEffect_.DrawScreenSpace(*GetActiveCamera(), 160.0f);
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
	DrawHud();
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
	GetGlobalVariables()->AddItem(className, "GameOverMaDelay", kGameOverMaDelay);
	GetGlobalVariables()->AddItem(className, "GameOverKeDelay", kGameOverKeDelay);
	GetGlobalVariables()->AddItem(className, "GameOverLetterAppearTime", kGameOverLetterAppearTime);
	GetGlobalVariables()->AddItem(className, "GameOverButtonDelay", kGameOverButtonDelay);
	GetGlobalVariables()->AddItem(className, "GameOverButtonAppearTime", kGameOverButtonAppearTime);
	GetGlobalVariables()->AddItem(className, "HitStopDuration", kHitStopDuration);
	GetGlobalVariables()->AddItem(className, "BattleStartFlashDuration", kBattleStartFlashDuration);
	GetGlobalVariables()->AddItem(className, "BattleStartFlashMaxAlpha", kBattleStartFlashMaxAlpha);
	GetGlobalVariables()->AddItem(className, "BattleStartFlashCount", kBattleStartFlashCount);
	GetGlobalVariables()->AddItem(className, "BattleStartCutInExitTime", kBattleStartCutInExitTime);
	GetGlobalVariables()->AddItem(className, "FinalChasePlayerSpeedMultiplier", kFinalChasePlayerSpeedMultiplier);
	GetGlobalVariables()->AddItem(className, "BgmVolume", kBgmVolume);
	GetGlobalVariables()->AddItem(className, "SkyClearFadeDelay", kSkyClearFadeDelay);
	GetGlobalVariables()->AddItem(className, "SkyClearFadeDuration", kSkyClearFadeDuration);
	GetGlobalVariables()->AddItem(className, "BossHudAppearTime", kBossHudAppearTime);
	GetGlobalVariables()->AddItem(className, "BossHudSlideDistance", kBossHudSlideDistance);
	GetGlobalVariables()->AddItem(className, "BossHpBlinkTime", kBossHpBlinkTime);
	GetGlobalVariables()->AddItem(className, "BossHpBlinkFrequency", kBossHpBlinkFrequency);
	GetGlobalVariables()->AddItem(className, "BossHpColorMultiplier", kBossHpColorMultiplier);
	GetGlobalVariables()->AddItem(className, "OperationUiIdleDelay", kOperationUiIdleDelay);
	GetGlobalVariables()->AddItem(className, "OperationUiActiveAlpha", kOperationUiActiveAlpha);
	GetGlobalVariables()->AddItem(className, "OperationUiFadeSpeed", kOperationUiFadeSpeed);
	GetGlobalVariables()->AddItem(className, "EnterSeVolume", kEnterSeVolume);
	GetGlobalVariables()->AddItem(className, "BackTitleSeVolume", kBackTitleSeVolume);
	GetGlobalVariables()->AddItem(className, "CutInSeVolume", kCutInSeVolume);
	GetGlobalVariables()->AddItem(className, "StarSeVolume", kStarSeVolume);
	GetGlobalVariables()->AddItem(className, "GameOverSeVolume", kGameOverSeVolume);
}

void GameScene::ApplyGlobalVariables() {
	//=============各ゲーム要素の調整値を反映=============
	Player::ApplyGlobalVariables();
	Boss::ApplyGlobalVariables();
	ShockWave::ApplyGlobalVariables();
	kGameOverFadeDuration = GetGlobalVariables()->GetValue<float>(className, "GameOverFadeDuration");
	kGameOverMaxAlpha = GetGlobalVariables()->GetValue<float>(className, "GameOverMaxAlpha");
	kDeathGameOverDelay = GetGlobalVariables()->GetValue<float>(className, "DeathGameOverDelay");
	kGameOverMaDelay = GetGlobalVariables()->GetValue<float>(className, "GameOverMaDelay");
	kGameOverKeDelay = GetGlobalVariables()->GetValue<float>(className, "GameOverKeDelay");
	kGameOverLetterAppearTime = GetGlobalVariables()->GetValue<float>(className, "GameOverLetterAppearTime");
	kGameOverButtonDelay = GetGlobalVariables()->GetValue<float>(className, "GameOverButtonDelay");
	kGameOverButtonAppearTime = GetGlobalVariables()->GetValue<float>(className, "GameOverButtonAppearTime");
	kHitStopDuration = GetGlobalVariables()->GetValue<float>(className, "HitStopDuration");
	kBattleStartFlashDuration = GetGlobalVariables()->GetValue<float>(className, "BattleStartFlashDuration");
	kBattleStartFlashMaxAlpha = GetGlobalVariables()->GetValue<float>(className, "BattleStartFlashMaxAlpha");
	kBattleStartFlashCount = GetGlobalVariables()->GetValue<int32_t>(className, "BattleStartFlashCount");
	kBattleStartCutInExitTime = GetGlobalVariables()->GetValue<float>(className, "BattleStartCutInExitTime");
	kFinalChasePlayerSpeedMultiplier = GetGlobalVariables()->GetValue<float>(className, "FinalChasePlayerSpeedMultiplier");
	kBgmVolume = GetGlobalVariables()->GetValue<float>(className, "BgmVolume");
	kSkyClearFadeDelay = GetGlobalVariables()->GetValue<float>(className, "SkyClearFadeDelay");
	kSkyClearFadeDuration = GetGlobalVariables()->GetValue<float>(className, "SkyClearFadeDuration");
	kBossHudAppearTime = GetGlobalVariables()->GetValue<float>(className, "BossHudAppearTime");
	kBossHudSlideDistance = GetGlobalVariables()->GetValue<float>(className, "BossHudSlideDistance");
	kBossHpBlinkTime = GetGlobalVariables()->GetValue<float>(className, "BossHpBlinkTime");
	kBossHpBlinkFrequency = GetGlobalVariables()->GetValue<float>(className, "BossHpBlinkFrequency");
	kBossHpColorMultiplier = GetGlobalVariables()->GetValue<Vector3>(className, "BossHpColorMultiplier");
	kOperationUiIdleDelay = GetGlobalVariables()->GetValue<float>(className, "OperationUiIdleDelay");
	kOperationUiActiveAlpha = GetGlobalVariables()->GetValue<float>(className, "OperationUiActiveAlpha");
	kOperationUiFadeSpeed = GetGlobalVariables()->GetValue<float>(className, "OperationUiFadeSpeed");
	kEnterSeVolume = GetGlobalVariables()->GetValue<float>(className, "EnterSeVolume");
	kBackTitleSeVolume = GetGlobalVariables()->GetValue<float>(className, "BackTitleSeVolume");
	kCutInSeVolume = GetGlobalVariables()->GetValue<float>(className, "CutInSeVolume");
	kStarSeVolume = GetGlobalVariables()->GetValue<float>(className, "StarSeVolume");
	kGameOverSeVolume = GetGlobalVariables()->GetValue<float>(className, "GameOverSeVolume");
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
	particle.scale = 1.15f;
	particle.scaleVelocity = 4.5f;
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
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{positionX, 360.0f},
	};
	DrawSprite(battleStartCutInSprite_, cutInTransform);
}

//=============討伐後の空演出=============

void GameScene::UpdateSkyClearEffect() {
	if (!isSkyClearFadeActive_) {
		skyDome_->SetOpacity(1.0f);
		return;
	}

	skyClearFadeTimer_ += GetDeltaTime();
	const float fadeDuration = (std::max)(kSkyClearFadeDuration, 0.01f);
	const float progress = std::clamp((skyClearFadeTimer_ - (std::max)(kSkyClearFadeDelay, 0.0f)) / fadeDuration, 0.0f, 1.0f);
	skyDome_->SetOpacity(1.0f - Ease::InOutCubic(progress));
}

//=============戦闘HUD=============

void GameScene::UpdateHud() {
	const float deltaTime = GetDeltaTime();
	playerHudIntroTimer_ += deltaTime;
	const int32_t currentPlayerHpCount = GetPlayerHudHealthCount();
	if (blinkingPlayerHpIndex_ < 0 && currentPlayerHpCount < displayedPlayerHpCount_) {
		blinkingPlayerHpIndex_ = displayedPlayerHpCount_ - 1;
		playerHpBlinkTimer_ = 0.0f;
	} else if (currentPlayerHpCount > displayedPlayerHpCount_) {
		displayedPlayerHpCount_ = currentPlayerHpCount;
	}

	if (blinkingPlayerHpIndex_ >= 0) {
		playerHpBlinkTimer_ += deltaTime;
		if (playerHpBlinkTimer_ >= (std::max)(kBossHpBlinkTime, 0.01f)) {
			displayedPlayerHpCount_ = (std::max)(displayedPlayerHpCount_ - 1, currentPlayerHpCount);
			blinkingPlayerHpIndex_ = -1;
			playerHpBlinkTimer_ = 0.0f;
		}

	}

	if (!isBossHudVisible_ && boss_->IsBattleIntroActive()) {
		isBossHudVisible_ = true;
		bossHudIntroTimer_ = 0.0f;
		displayedBossHealth_ = boss_->GetMaxHealth();
	}

	if (isBossHudVisible_) {
		bossHudIntroTimer_ += deltaTime;
		const int32_t currentHealth = boss_->GetHealth();
		if (blinkingBossHpIndex_ < 0 && currentHealth < displayedBossHealth_) {
			blinkingBossHpIndex_ = displayedBossHealth_ - 1;
			bossHpBlinkTimer_ = 0.0f;
		}

		if (blinkingBossHpIndex_ >= 0) {
			bossHpBlinkTimer_ += deltaTime;
			if (bossHpBlinkTimer_ >= (std::max)(kBossHpBlinkTime, 0.01f)) {
				displayedBossHealth_ = (std::max)(displayedBossHealth_ - 1, currentHealth);
				blinkingBossHpIndex_ = -1;
				bossHpBlinkTimer_ = 0.0f;
			}

		}

	}

	if (HasGameplayInput()) {
		operationIdleTimer_ = 0.0f;
	} else {
		operationIdleTimer_ += deltaTime;
	}

	const float targetAlpha = operationIdleTimer_ >= (std::max)(kOperationUiIdleDelay, 0.0f) ? 1.0f : std::clamp(kOperationUiActiveAlpha, 0.0f, 1.0f);
	const float fadeT = 1.0f - std::exp(-(std::max)(kOperationUiFadeSpeed, 0.0f) * deltaTime);
	operationUiAlpha_ = std::lerp(operationUiAlpha_, targetAlpha, fadeT);
}

void GameScene::DrawHud() {
	const Transform2D operationTransform = {
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	if (IsPadConnected()) {
		padOperationSprite_.material_.color = { 1.0f, 1.0f, 1.0f, operationUiAlpha_ };
		DrawSprite(padOperationSprite_, operationTransform);
	} else {
		keyboardOperationSprite_.material_.color = { 1.0f, 1.0f, 1.0f, operationUiAlpha_ };
		DrawSprite(keyboardOperationSprite_, operationTransform);
	}

	const float playerAppearTime = (std::max)(kBossHudAppearTime, 0.01f);
	const float playerAppearProgress = std::clamp(playerHudIntroTimer_ / playerAppearTime, 0.0f, 1.0f);
	const float playerAppearEase = Ease::OutCubic(playerAppearProgress);
	const float playerHudPositionX = 640.0f + std::lerp(kBossHudSlideDistance, 0.0f, playerAppearEase);
	const Transform2D playerHudTransform = {
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{playerHudPositionX, 360.0f},
	};
	const int32_t playerHpCount = std::clamp(displayedPlayerHpCount_, 0, static_cast<int32_t>(playerHpSprites_.size()));
	for (int32_t i = 0; i < playerHpCount; ++i) {
		float hpAlpha = playerAppearEase;
		if (i == blinkingPlayerHpIndex_) {
			const float blinkWave = 0.5f + 0.5f * std::cos(playerHpBlinkTimer_ * kBossHpBlinkFrequency * 2.0f * std::numbers::pi_v<float>);
			hpAlpha *= blinkWave;
		}

		playerHpSprites_[i].material_.color = { 1.0f, 1.0f, 1.0f, hpAlpha };
		DrawSprite(playerHpSprites_[i], playerHudTransform);
	}

	if (!isBossHudVisible_) {
		return;
	}

	const float appearTime = (std::max)(kBossHudAppearTime, 0.01f);
	const float appearProgress = std::clamp(bossHudIntroTimer_ / appearTime, 0.0f, 1.0f);
	const float appearEase = Ease::OutCubic(appearProgress);
	const float hudPositionX = 640.0f - std::lerp(kBossHudSlideDistance, 0.0f, appearEase);
	const Transform2D hudTransform = {
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{hudPositionX, 360.0f},
	};
	bossHpBarSprite_.material_.color = { 1.0f, 1.0f, 1.0f, appearEase };
	DrawSprite(bossHpBarSprite_, hudTransform);
	bossNameSprite_.material_.color = { 1.0f, 1.0f, 1.0f, appearEase };
	DrawSprite(bossNameSprite_, hudTransform);

	const int32_t healthCount = std::clamp(displayedBossHealth_, 0, static_cast<int32_t>(bossHpSprites_.size()));
	for (int32_t i = 0; i < healthCount; ++i) {
		float hpAlpha = appearEase;
		if (i == blinkingBossHpIndex_) {
			const float blinkWave = 0.5f + 0.5f * std::cos(bossHpBlinkTimer_ * kBossHpBlinkFrequency * 2.0f * std::numbers::pi_v<float>);
			hpAlpha *= blinkWave;
		}

		bossHpSprites_[i].material_.color = { kBossHpColorMultiplier.x, kBossHpColorMultiplier.y, kBossHpColorMultiplier.z, hpAlpha };
		DrawSprite(bossHpSprites_[i], hudTransform);
	}

}

bool GameScene::HasGameplayInput() const {
	const Vector2 mouseMovement = GetMouseMovement();
	const bool hasMouseInput = Vector3Math::LengthSq(Vector3{ mouseMovement.x, 0.0f, mouseMovement.y }) > 0.01f ||
		IsMousePress(MouseLeft) || IsMousePress(MouseRight) || std::abs(GetMouseScroll()) > 0.01f;
	if (IsPadConnected()) {
		const Vector2 leftStick = GetLeftStick();
		const Vector2 rightStick = GetRightStick();
		const bool hasStickInput = Vector3Math::LengthSq(Vector3{ leftStick.x, 0.0f, leftStick.y }) > 0.01f ||
			Vector3Math::LengthSq(Vector3{ rightStick.x, 0.0f, rightStick.y }) > 0.01f;
		return hasStickInput || IsPadPress(PadButton::A) || IsPadPress(PadButton::B) || IsPadPress(PadButton::RightStick);
	}

	return hasMouseInput || IsKeyPress(DIK_W) || IsKeyPress(DIK_A) || IsKeyPress(DIK_S) || IsKeyPress(DIK_D) ||
		IsKeyPress(DIK_SPACE) || IsKeyPress(DIK_J) || IsKeyPress(DIK_LSHIFT) || IsKeyPress(DIK_Q);
}

int32_t GameScene::GetPlayerHudHealthCount() const {
	const int32_t maxHealth = (std::max)(player_->GetMaxHealth(), 1);
	const int32_t health = std::clamp(player_->GetHealth(), 0, maxHealth);
	if (health == 0) {
		return 0;
	}

	const int32_t hpSlotCount = static_cast<int32_t>(playerHpSprites_.size());
	return std::clamp((health * hpSlotCount + maxHealth - 1) / maxHealth, 1, hpSlotCount);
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
	isGameOverMaSePlayed_ = false;
	isGameOverKeSePlayed_ = false;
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
	if (!isGameOverMaSePlayed_ && gameOverFadeTime_ >= kGameOverMaDelay) {
		SoundPlay(*gameOverSe_, kGameOverSeVolume, false);
		isGameOverMaSePlayed_ = true;
	}

	if (!isGameOverKeSePlayed_ && gameOverFadeTime_ >= kGameOverKeDelay) {
		SoundPlay(*gameOverSe_, kGameOverSeVolume, false);
		isGameOverKeSePlayed_ = true;
	}

	//=============ゲームオーバー後の画面遷移入力=============
	const bool canAcceptInput = gameOverFadeTime_ >= kGameOverButtonDelay;
	const bool isRetryTriggered = canAcceptInput && (IsKeyTrigger(DIK_SPACE) || IsPadTrigger(PadButton::A));
	if (isRetryTriggered) {
		SoundPlay(*enterSe_, kEnterSeVolume, false);
		ChangeScene(std::make_unique<GameScene>());
	}

	const bool isTitleTriggered = canAcceptInput && (IsKeyTrigger(DIK_RETURN) || IsKeyTrigger(DIK_ESCAPE) || IsPadTrigger(PadButton::B));
	if (isTitleTriggered) {
		SoundPlay(*backTitleSe_, kBackTitleSeVolume, false);
		ChangeScene(std::make_unique<TitleScene>());
	}

#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Retry: Space / Pad A");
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
	const float fadeProgress = std::clamp(gameOverFadeTime_ / fadeDuration, 0.0f, 1.0f);
	gameOverOverlaySprite_.material_.color = { 1.0f, 1.0f, 1.0f, fadeProgress * maxAlpha };
	const Transform2D overlayTransform = {
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};

	DrawSprite(gameOverOverlaySprite_, overlayTransform);

	const float letterAppearTime = (std::max)(kGameOverLetterAppearTime, 0.01f);
	const float maProgress = std::clamp((gameOverFadeTime_ - kGameOverMaDelay) / letterAppearTime, 0.0f, 1.0f);
	const float keProgress = std::clamp((gameOverFadeTime_ - kGameOverKeDelay) / letterAppearTime, 0.0f, 1.0f);
	const float maScale = std::lerp(1.2f, 1.0f, Ease::OutBack(maProgress));
	const float keScale = std::lerp(1.2f, 1.0f, Ease::OutBack(keProgress));
	const Transform2D maTransform = {
		.scale{1280.0f * maScale, 720.0f * maScale},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	const Transform2D keTransform = {
		.scale{1280.0f * keScale, 720.0f * keScale},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	gameOverMaSprite_.material_.color = { 1.0f, 1.0f, 1.0f, Ease::OutCubic(maProgress) };
	gameOverKeSprite_.material_.color = { 1.0f, 1.0f, 1.0f, Ease::OutCubic(keProgress) };
	DrawSprite(gameOverMaSprite_, maTransform);
	DrawSprite(gameOverKeSprite_, keTransform);

	const float buttonAppearTime = (std::max)(kGameOverButtonAppearTime, 0.01f);
	const float buttonProgress = std::clamp((gameOverFadeTime_ - kGameOverButtonDelay) / buttonAppearTime, 0.0f, 1.0f);
	if (IsPadConnected()) {
		gameOverPadButtonSprite_.material_.color = { 1.0f, 1.0f, 1.0f, Ease::OutCubic(buttonProgress) };
		DrawSprite(gameOverPadButtonSprite_, overlayTransform);
	} else {
		gameOverKeyboardButtonSprite_.material_.color = { 1.0f, 1.0f, 1.0f, Ease::OutCubic(buttonProgress) };
		DrawSprite(gameOverKeyboardButtonSprite_, overlayTransform);
	}

}
