#include "GameScene.h"
#include <NemoEngine/Core/Utility/Easing/Easing.h>
#include <algorithm>
#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

void GameScene::Initialize() {
    GameSound::Initialize();
    GameSound::StartBgm(GameSound::Id::kTutorialBgm);
    GlobalVariables(VariableMode::kRegister);
    GlobalVariables(VariableMode::kApply);
    result_.Initialize();
    ui_.Initialize();
    gamePhase_ = GamePhase::kStart;
#ifdef NEMO_DEV_TOOLS
    gamePhase_ = initialGamePhase_;
#endif

    Player::RegisterGlobalVariables();
    const Vector2 resolution = GetResolution();
    camera_.Initialize(resolution.x, resolution.y);
    camera_.SetPerspective(AngleMath::DegreeToRadian(45.0f), resolution.x / resolution.y, 0.1f, 2000.0f);
    SetActiveCamera(&camera_);
    Vector3 playerPosition = startPlayerPosition_;
    if (gamePhase_ == GamePhase::kBossBattle) {
        playerPosition = bossPlayerPosition_;
    }

    directionalLight_.direction_ = Vector3Math::Normalize(Vector3{0.0f,-1.0f,1.0f});
    environment_.Initialize(groundY_);

    player_.Initialize(&bulletManager_, playerPosition, groundY_);
    player_.SetCamera(&camera_);
    cameraController_.Initialize(&camera_, &player_);
    boss_.Initialize({12.0f, 4.0f, 0.0f});
    boss_.SetCamera(&camera_);
    boss_.SetPlayerTransform(&player_.GetTransform());
    if (gamePhase_ == GamePhase::kBossBattle) {
        cameraController_.SnapToBossBattle();
        StartBossBattle();
    }
}

void GameScene::Update() {
    GetGlobalVariables()->Update();
    GameSound::Update();
    player_.UpdateDamageParticles();
    GlobalVariables(VariableMode::kApply);


    environment_.Update();
    ui_.Update(static_cast<float>(player_.GetHp()) / Player::kMaxHp, static_cast<float>(boss_.GetHp()) / Boss::kMaxHp, player_.GetChargeRatio(), gamePhase_ == GamePhase::kBossBattle);
    if (result_.Update()) {
        ChangeScene(std::make_unique<GameScene>());
        return;
    }

    if (gamePhase_ == GamePhase::kClear) {
        clearCameraTimer_ += GetDeltaTime();
        const float progress = Ease::OutCubic(std::clamp(clearCameraTimer_, 0.0f, 1.0f));
        const Vector3 playerPosition = player_.GetTransform().translate;
        Transform transform = clearCameraStartTransform_;
        transform.translate = Vector3Math::Lerp(clearCameraStartTransform_.translate, playerPosition + result_.GetClearCameraOffset(), progress);
        transform.rotation = QuaternionMath::Slerp(clearCameraStartTransform_.rotation, QuaternionMath::Identity(), progress);
        camera_.SetTransform(transform);
        camera_.UpdateMatrix();
        return;
    }

    if (gamePhase_ == GamePhase::kBossDefeat) {
        boss_.Update();
        if (boss_.IsDefeatFinished()) {
            gamePhase_ = GamePhase::kClear;
            clearCameraTimer_ = 0.0f;
            clearCameraStartTransform_ = camera_.GetTransform();
            result_.Start(GameResult::State::kClear);
            GameSound::Play(GameSound::Id::kClearFanfare);
        }

        return;
    }

    if (result_.IsActive()) {
        return;
    }

    if (gamePhase_ == GamePhase::kPlayerDefeat) {
        player_.Update();
        if (player_.IsDefeatFinished()) {
            result_.Start(GameResult::State::kGameOver);
        }

        return;
    }

    if (!boss_.IsIntroPlaying()) {
        player_.Update();
    }

    bulletManager_.Update();
    if (gamePhase_ == GamePhase::kStart && player_.GetTransform().translate.x >= bossAreaEntryX_) {
        StartBossBattle();
    }

    switch (gamePhase_) {
    case GamePhase::kStart:
        cameraController_.Update();
        break;
    case GamePhase::kBossBattle: {
        boss_.Update();
        Boss::CameraMotion motion;
        if (boss_.GetCameraMotion(motion)) {
            cameraController_.UpdateBossBattle(&motion.focus, motion.lookAngle, motion.response, motion.zoom, motion.heightOffset);
        } else {
            cameraController_.UpdateBossBattle();
        }

        break;
    }

    }

    if (gamePhase_ == GamePhase::kBossBattle && !boss_.IsIntroPlaying()) {
        CollisionCheck();
        if (player_.GetHp() <= 0) {
            StartGameOver();
        } else if (boss_.GetHp() <= 0) {
            StartClear();
        }
    }
}

void GameScene::CollisionCheck() {
    collisionManager_.ClearColliders();
    collisionManager_.AddObject(player_);
    for (auto& box : boss_.GetBoxes()) {
        collisionManager_.AddObject(box);
    }

    for (const auto& bullet : bulletManager_.GetPlayerBullets()) {
        if (!bullet->IsDead()) {
            collisionManager_.AddObject(*bullet);
        }
    }

    collisionManager_.CheckAndNotify();
}

void GameScene::Draw() {
    DebugImGui();
    GameSound::DebugImGui();
    environment_.Draw(camera_);
    if (gamePhase_ != GamePhase::kBossDefeat && gamePhase_ != GamePhase::kClear) {
        bulletManager_.Draw();
    }

    player_.Draw();
    if (gamePhase_ == GamePhase::kBossBattle || gamePhase_ == GamePhase::kBossDefeat || gamePhase_ == GamePhase::kPlayerDefeat) {
        boss_.Draw();
    }

    if (gamePhase_ != GamePhase::kClear) {
        ui_.Draw();
    }

    result_.Draw();

    NemoEngine::ApplyPostEffect("Fog", fog_);
    if (gamePhase_ != GamePhase::kClear) {
        NemoEngine::ApplyPostEffect("DepthOfField", dof_);
    }

}

void GameScene::StartBossBattle() {
    player_.CancelActions();
    GameSound::StartBgm(GameSound::Id::kBossPre);
    gamePhase_ = GamePhase::kBossBattle;
    cameraController_.StartBossBattle();
    boss_.SetBattleArea(cameraController_.GetBossArea(), groundY_);
    boss_.ChangeState(Boss::State::kIntro);
}

void GameScene::StartClear() {
    if (gamePhase_ == GamePhase::kBossDefeat || gamePhase_ == GamePhase::kClear || gamePhase_ == GamePhase::kPlayerDefeat || result_.IsActive()) {
        return;
    }

    player_.CancelActions();
    GameSound::StopAll();
    camera_.StopShake();
    gamePhase_ = GamePhase::kBossDefeat;
    boss_.ChangeState(Boss::State::kDefeat);
}

void GameScene::StartGameOver() {
    if (gamePhase_ == GamePhase::kPlayerDefeat || gamePhase_ == GamePhase::kBossDefeat || gamePhase_ == GamePhase::kClear || result_.IsActive()) {
        return;
    }

    GameSound::StopAll();
    GameSound::Play(GameSound::Id::kDamage);
    gamePhase_ = GamePhase::kPlayerDefeat;
    player_.StartDefeat();
}

///==========================
// デバッグ
///==========================

void GameScene::DebugImGui() {
#ifdef USE_IMGUI
    ImGui::Begin("Game");
    ImGui::Text("Player HP: %d / %d", player_.GetHp(), Player::kMaxHp);
    ImGui::ProgressBar(static_cast<float>(player_.GetHp()) / Player::kMaxHp, {-1.0f, 0.0f}, "Player");
    ImGui::Text("Boss HP: %d / %d", boss_.GetHp(), Boss::kMaxHp);
    ImGui::ProgressBar(static_cast<float>(boss_.GetHp()) / Boss::kMaxHp, {-1.0f, 0.0f}, "Boss");

#ifdef NEMO_DEV_TOOLS
    bool isPlayerHpLocked = player_.IsHpLocked();
    if (ImGui::Checkbox("Player HP Lock", &isPlayerHpLocked)) {
        player_.SetHpLocked(isPlayerHpLocked);
    }

    bool isBossHpLocked = boss_.IsHpLocked();
    if (ImGui::Checkbox("Boss HP Lock", &isBossHpLocked)) {
        boss_.SetHpLocked(isBossHpLocked);
    }

#endif
    ImGui::BeginDisabled(result_.IsActive());
    if (ImGui::Button("Game Over")) {
        StartGameOver();
    }

    ImGui::SameLine();
    if (ImGui::Button("Clear")) {
        StartClear();
    }

    ImGui::EndDisabled();

    if (ImGui::CollapsingHeader("Start Settings")) {
        ImGui::DragFloat3("Player Start Position", &startPlayerPosition_.x, 0.1f);
        ImGui::DragFloat3("Boss Start Position", &bossPlayerPosition_.x, 0.1f);
        ImGui::TextUnformatted("Positions apply when the scene restarts.");
        if (ImGui::Button("Return to Start")) {
            GlobalVariables(VariableMode::kWrite);
            ChangeScene(std::make_unique<GameScene>());
        }

    }

    if (ImGui::CollapsingHeader("Fog")) {
        ImGui::ColorEdit3("Color##Fog", &fog_.color.x);
        ImGui::DragFloat("Start Distance##Fog", &fog_.startDistance, 0.1f, 0.0f, fog_.endDistance - 0.01f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::DragFloat("End Distance##Fog", &fog_.endDistance, 0.1f, fog_.startDistance + 0.01f, 10000.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::DragFloat("Strength##Fog", &fog_.strength, 0.01f, 0.0f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
    }

    if (ImGui::CollapsingHeader("Depth Of Field")) {
        ImGui::DragFloat("Focus Distance##DOF", &dof_.focusDistance, 0.1f, 0.0f, 10000.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::DragFloat("Focus Range##DOF", &dof_.focusRange, 0.1f, 0.0f, 10000.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::DragFloat("Blur Distance##DOF", &dof_.blurDistance, 0.1f, 0.01f, 10000.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::DragFloat("Max Blur Radius (px)##DOF", &dof_.maxBlurRadius, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
    }

    GlobalVariables(VariableMode::kWrite);
    if (ImGui::Button("Save Start Settings")) {
        GetGlobalVariables()->SaveFile("Game Start");
    }

    if (ImGui::Button("Save Fog")) {
        GetGlobalVariables()->SaveFile("Fog");
    }

    ImGui::SameLine();
    if (ImGui::Button("Save Depth Of Field")) {
        GetGlobalVariables()->SaveFile("Depth Of Field");
    }

    ImGui::End();
#endif
}

///==========================
// 調整値の登録・適用・保存
///==========================

void GameScene::GlobalVariables(VariableMode mode) {
    auto* variables = GetGlobalVariables();
    variables->CreateGroup("Fog");
    variables->CreateGroup("Depth Of Field");
    variables->CreateGroup("Game Start");
    auto item = [&](const std::string& group, const std::string& key, auto& value) {
        if (mode == VariableMode::kRegister) {
            variables->AddItem(group, key, value);
        } else if (mode == VariableMode::kWrite) {
            variables->SetValue(group, key, value);
        } else {
            variables->ApplyValue(group, key, value);
        }

    };

    item("Game Start", "playerPosition", startPlayerPosition_);
    item("Game Start", "bossPlayerPosition", bossPlayerPosition_);
    item("Fog", "color", fog_.color);
    item("Fog", "startDistance", fog_.startDistance);
    item("Fog", "endDistance", fog_.endDistance);
    item("Fog", "strength", fog_.strength);
    item("Depth Of Field", "focusDistance", dof_.focusDistance);
    item("Depth Of Field", "focusRange", dof_.focusRange);
    item("Depth Of Field", "blurDistance", dof_.blurDistance);
    item("Depth Of Field", "maxBlurRadius", dof_.maxBlurRadius);
}
