#pragma once
#include <NemoEngine/Physics/Collision/CollisionManager.h>
#include "Game/Object/Player.h"
#include "Game/Object/Boss/Boss.h"

#include "Game/Camera/CameraController.h"
#include "Game/System/BulletManager.h"
#include "GameResult.h"


class GameScene : public NemoEngine::BaseScene {
public:
    void StartGameOver() { result_.Start(GameResult::State::kGameOver); }
    void StartClear() { result_.Start(GameResult::State::kClear); }

private:
    enum class GamePhase { kStart, kBossBattle };

    void Initialize() override;
    void Update() override;
    void Draw() override;

    void CollisionCheck();
    void StartBossBattle();

    GamePhase gamePhase_ = GamePhase::kStart;
    GameResult result_;
#ifdef NEMO_DEV_TOOLS
    GamePhase initialGamePhase_ = GamePhase::kBossBattle;
#endif

    NemoEngine::Vector3 startPlayerPosition_ = {-8.0f, 1.0f, 0.0f};
    NemoEngine::Vector3 bossPlayerPosition_ = {1.0f, 1.0f, 0.0f};
    float bossAreaEntryX_ = 0.0f;

    NemoEngine::Camera camera_;
    CameraController cameraController_;
    BulletManager bulletManager_;

    NemoEngine::CollisionManager collisionManager_;


    Player player_;
    Boss boss_;
    NemoEngine::Model groundModel_;
    NemoEngine::Transform groundTransform_;
    static constexpr float groundY_ = 0.5f;
};
