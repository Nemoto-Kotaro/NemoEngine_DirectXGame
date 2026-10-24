#pragma once
#include <NemoEngine/Physics/Collision/CollisionManager.h>
#include "Game/Object/Player.h"
#include "Game/Object/Boss.h"
#include "Game/Map/MapChipField.h"
#include "Game/Camera/CameraController.h"
#include "Game/System/BulletManager.h"
#include <vector>

class GameScene : public NemoEngine::BaseScene {
private:
    void Initialize() override;
    void Update() override;
    void Draw() override;

    void CollisionCheck();

    NemoEngine::Camera camera_;
    CameraController cameraController_;
    BulletManager bulletManager_;

    NemoEngine::CollisionManager collisionManager_;

    MapChipField map_;
    Player player_;
    Boss boss_;
    NemoEngine::Model blockModel_;
    std::vector<NemoEngine::Transform> blocks_;
    bool isInitialized_ = false;
};
