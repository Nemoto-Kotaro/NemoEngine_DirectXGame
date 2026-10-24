#include "GameScene.h"
#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

void GameScene::Initialize() {
    result_.Initialize();
    gamePhase_ = GamePhase::kStart;
#ifdef NEMO_DEV_TOOLS
    gamePhase_ = initialGamePhase_;
#endif
    Player::RegisterGlobalVariables();
    const Vector2 resolution = GetResolution();
    camera_.Initialize(resolution.x, resolution.y);
    camera_.SetPerspective(AngleMath::DegreeToRadian(45.0f), resolution.x / resolution.y, 0.1f, 2000.0f);
    SetActiveCamera(&camera_);
    groundModel_ = CreatePrimitiveModel(PrimitiveType::Cube);
    groundModel_.GetMaterial(0).color = {0.65f, 0.65f, 0.65f, 1.0f};
    groundTransform_.scale = {50.0f, 0.5f, 0.5f};
    groundTransform_.translate = {5.0f, groundY_ - groundTransform_.scale.y, 0.0f};
    Vector3 playerPosition = startPlayerPosition_;
    if (gamePhase_ == GamePhase::kBossBattle) playerPosition = bossPlayerPosition_;
    player_.Initialize(&bulletManager_, playerPosition, groundY_);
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
#ifdef USE_IMGUI
    ImGui::Begin("Game Result");
    ImGui::BeginDisabled(result_.IsActive());
    if (ImGui::Button("Game Over")) StartGameOver();
    ImGui::SameLine();
    if (ImGui::Button("Clear")) StartClear();
    ImGui::EndDisabled();
    ImGui::End();
#endif
    if (result_.Update()) {
        ChangeScene(std::make_unique<GameScene>());
        return;
    }
    if (result_.IsActive()) return;

    if (!boss_.IsIntroPlaying()) player_.Update();
    bulletManager_.Update();
    if (gamePhase_ == GamePhase::kStart && player_.GetTransform().translate.x >= bossAreaEntryX_) StartBossBattle();
    switch (gamePhase_) {
    case GamePhase::kStart:
        cameraController_.Update();
        break;
    case GamePhase::kBossBattle:
        boss_.Update();
        cameraController_.UpdateBossBattle();
        break;
    }
}

void GameScene::CollisionCheck() {
    collisionManager_.ClearColliders();
    collisionManager_.CheckAndNotify();
}

void GameScene::Draw() {
    groundTransform_.translate.x = player_.GetTransform().translate.x;
    groundModel_.Draw(groundTransform_);
    bulletManager_.Draw();
    player_.Draw();
    if (gamePhase_ == GamePhase::kBossBattle) boss_.Draw();
    result_.Draw();
}

void GameScene::StartBossBattle() {
    gamePhase_ = GamePhase::kBossBattle;
    boss_.SetBattleArea(cameraController_.GetBossArea(), groundY_);
    boss_.ChangeState(Boss::State::kIntro);
}
