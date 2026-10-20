#include "GameScene.h"
#include "TitleScene.h"
#include <NemoEngine/Physics/Collision/CollisionCheck.h>
#include <stdexcept>
#ifdef USE_IMGUI
#include <imgui.h>
#endif
using namespace NemoEngine;

void GameScene::Initialize() {
    Player::RegisterGlobalVariables();
    Enemy::RegisterGlobalVariables();
    ShieldEnemy::RegisterGlobalVariables();
    stageManager_.StageLoadCSV();
    map_.LoadMapChipCsv("resources/fields/" + stageManager_.GetCurrentStageData().name + ".csv");
    const Vector2 resolution = GetResolution();
    camera_.Initialize(resolution.x, resolution.y);
    camera_.SetPerspective(0.45f, resolution.x / resolution.y, 0.1f, 2000.0f);
    SetActiveCamera(&camera_);
    playerModel_ = ModelLoad("resources/Player/Player.obj");
    attackModel_ = ModelLoad("resources/AttackEffect/AttackEffect.obj");
    blockModel_ = ModelLoad("resources/Block_Crate/Block_Crate.obj");
    enemyModel_ = ModelLoad("resources/Enemy/Enemy.obj");
    shieldModel_ = ModelLoad("resources/ShieldEnemy/ShieldEnemy.obj");
    hitModel_ = ModelLoad("resources/hitEffect/hitEffect.obj");
    guardModel_ = ModelLoad("resources/GuardEffect/GuardEffect.obj");
    particleModel_ = ModelLoad("resources/Particle/Particle.obj");
    skyModel_ = ModelLoad("resources/CelestialSphere/CelestialSphere.obj");

    for (auto* model : {&playerModel_, &attackModel_, &hitModel_, &guardModel_, &particleModel_}) {
        for (size_t i = 0; i < model->GetSubMeshCount(); ++i) { model->GetMaterial(i).alphaMode = AlphaMode::kOpaque; }
    }

    for (size_t i = 0; i < skyModel_.GetSubMeshCount(); ++i) { skyModel_.GetMaterial(i).enableLighting = false; }
    for (uint32_t y = 0; y < map_.GetNumBlockVertical(); ++y) {
        for (uint32_t x = 0; x < map_.GetNumBlockHorizontal(); ++x) {
            const Vector3 position = map_.GetMapChipPositionByIndex(x, y);
            switch (map_.GetMapChipTypeByIndex(x, y)) {
            case MapChipType::kBlock: {
                Transform transform;
                transform.translate = position;
                blocks_.push_back(transform);
                break;
            }
            case MapChipType::kPlayer:
                if (player_) { throw std::runtime_error("Map has more than one player"); }
                player_ = std::make_unique<Player>();
                player_->Initialize(&playerModel_, &attackModel_, position);
                player_->SetMapChipField(&map_);
                break;
            case MapChipType::kEnemy: {
                std::unique_ptr<BaseEnemy> enemy;
                const uint8_t subId = map_.GetMapChipSubIDByIndex(x, y);
                if (subId == 0) { enemy = std::make_unique<Enemy>(); }
                else if (subId == 1) { enemy = std::make_unique<ShieldEnemy>(); }
                else { throw std::runtime_error("Unknown enemy sub ID"); }
                enemy->Initialize(subId == 0 ? &enemyModel_ : &shieldModel_, this, position);
                enemies_.push_back(std::move(enemy));
                break;
            }
            default: break;
            }
        }
    }
    if (!player_) { throw std::runtime_error("Map has no player spawn"); }
    cameraController_.Initialize(&camera_);
    cameraController_.SetTarget(player_.get());
    cameraController_.Reset();
    fade_.Initialize();
    fade_.Start(Fade::Status::FadeIn, 2.0f);
    PostUpdate();
}

void GameScene::Update() {
    Player::ApplyGlobalVariables();
    Enemy::ApplyGlobalVariables();
    ShieldEnemy::ApplyGlobalVariables();
#ifdef USE_IMGUI
    ImGui::Begin("Game");
    if (ImGui::Button("Reload")) { ChangeScene(std::make_unique<GameScene>()); }
    int mode = static_cast<int>(cameraController_.GetMode());
    const char* names[] = {"Follow", "ForcedScroll"};
    if (ImGui::Combo("Camera Mode", &mode, names, 2)) { cameraController_.SetMode(static_cast<Mode>(mode)); }
    ImGui::End();
#endif
    if (phase_ == Phase::FadeIn) {
        fade_.Update();
        if (fade_.IsFinished()) { phase_ = Phase::Play; cameraController_.SetIsScroll(true); }
    } else if (phase_ == Phase::FadeOut) {
        fade_.Update();
        if (fade_.IsFinished()) { ChangeScene(std::make_unique<TitleScene>()); }
    } else {
        player_->Update();
        enemies_.remove_if([](const auto& enemy) { return enemy->IsDead(); });
        for (auto& enemy : enemies_) { enemy->Update(); }
        effects_.remove_if([](const Effect& effect) { return effect.IsFinished(); });
        for (auto& effect : effects_) { effect.Update(); }
        if (phase_ == Phase::Play) {
            for (auto& enemy : enemies_) {
                if (!enemy->IsCollisionDisabled() && Intersects(player_->GetAABB(), enemy->GetAABB())) {
                    player_->OnCollision(enemy.get());
                    enemy->OnCollision(player_.get());
                }
            }
            if (player_->IsDead()) {
                phase_ = Phase::Death;
                cameraController_.SetIsScroll(false);
                deathEffect_ = std::make_unique<Effect>(particleModel_, Effect::Kind::Death, player_->GetWorldPosition());
            }
        } else if (deathEffect_) {
            deathEffect_->Update();
            if (deathEffect_->IsFinished()) { phase_ = Phase::FadeOut; fade_.Start(Fade::Status::FadeOut, 2.0f); }
        }
    }
    cameraController_.Update();
}
void GameScene::PostUpdate() {
    player_->UpdateMatrix();
    for (auto& enemy : enemies_) { enemy->UpdateMatrix(); }
}
void GameScene::Draw() {
    skyModel_.Draw(skyTransform_);
    for (auto& block : blocks_) { blockModel_.Draw(block); }
    player_->Draw();
    for (auto& enemy : enemies_) { enemy->Draw(); }
    for (auto& effect : effects_) { effect.Draw(); }
    if (deathEffect_ && !deathEffect_->IsFinished()) { deathEffect_->Draw(); }
    fade_.Draw();
}
void GameScene::CreateHitEffect(Vector3& position) { effects_.emplace_back(hitModel_, Effect::Kind::Hit, position); }
void GameScene::CreateGuardEffect(Vector3& position) { effects_.emplace_back(guardModel_, Effect::Kind::Guard, position); }
