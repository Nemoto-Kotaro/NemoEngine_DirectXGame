#include "GameScene.h"
#include <NemoEngine/Physics/Collision/CollisionManager.h>

using namespace NemoEngine;

void GameScene::Initialize() {
    isInitialized_ = false;
    blocks_.clear();
    Player::RegisterGlobalVariables();
    if (!map_.LoadMapChipCsv("resources/Maps/base.csv")) {
        Logger::Log("Failed to load map: resources/Maps/base.csv\n");
        return;
    }

    const Vector2 resolution = GetResolution();
    camera_.Initialize(resolution.x, resolution.y);
    camera_.SetPerspective(AngleMath::DegreeToRadian(45.0f), resolution.x / resolution.y, 0.1f, 2000.0f);
    SetActiveCamera(&camera_);
    blockModel_ = CreatePrimitiveModel(PrimitiveType::Cube);
    blockModel_.GetMaterial(0).color = {0.65f, 0.65f, 0.65f, 1.0f};
    bool isPlayerFound = false;
    for (uint32_t y = 0; y < map_.GetNumBlockVertical(); ++y) {
        for (uint32_t x = 0; x < map_.GetNumBlockHorizontal(); ++x) {
            const Vector3 position = map_.GetMapChipPositionByIndex(x, y);
            switch (map_.GetMapChipTypeByIndex(x, y)) {
            case MapChipType::kBlock: {
                const auto rect = map_.GetRectByIndex(x, y);
                Transform transform;
                transform.translate = position;
                transform.scale = {(rect.right - rect.left) / 2, (rect.top - rect.bottom) / 2, 0.5f};
                blocks_.push_back(transform);
                break;
            }
            case MapChipType::kPlayer:
                if (isPlayerFound) {
                    Logger::Log("Map has more than one player\n");
                    return;
                }
                player_.Initialize(&bulletManager_,position, &map_);
                isPlayerFound = true;
                break;
            default: break;
            }
        }
    }

    if (!isPlayerFound) {
        Logger::Log("Map has no player spawn\n");
        return;
    }

    cameraController_.Initialize(&camera_, &player_, &map_);
    boss_.Initialize();
    isInitialized_ = true;
}

void GameScene::Update() {
    if (!isInitialized_) return;
    player_.Update();
    boss_.Update();
    bulletManager_.Update();

    cameraController_.Update();
}


void GameScene::CollisionCheck() {
    collisionManager_.ClearColliders();



    collisionManager_.CheckAndNotify();
}

void GameScene::Draw() {
    if (!isInitialized_) return;
    for (auto& block : blocks_) { blockModel_.Draw(block); }

    bulletManager_.Draw();
    player_.Draw();
    boss_.Draw();
}
