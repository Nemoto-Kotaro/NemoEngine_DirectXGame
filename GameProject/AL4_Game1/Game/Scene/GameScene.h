#pragma once
#include <NemoEngine/Physics/Collision/CollisionManager.h>
#include "Game/Object/Player.h"
#include "Game/Object/Boss/Boss.h"
#include "Game/World/GameEnvironment.h"

#include "Game/Camera/CameraController.h"
#include "Game/System/BulletManager.h"
#include "GameResult.h"
#include "GameUI.h"
#include "Game/System/GameSound.h"


class GameScene : public NemoEngine::BaseScene {
public:
    ~GameScene() override { GameSound::StopAll(); }

    void StartGameOver();

    void StartClear();

private:
    enum class GamePhase { kStart, kBossBattle, kBossDefeat, kClear, kPlayerDefeat };

    void Initialize() override;
    void Update() override;
    void Draw() override;

    void CollisionCheck();
    void StartBossBattle();
    void DebugImGui();
    enum class VariableMode { kRegister, kApply, kWrite };
    void GlobalVariables(VariableMode mode);

    GamePhase gamePhase_ = GamePhase::kStart;
    float clearCameraTimer_ = 0.0f;
    NemoEngine::Transform clearCameraStartTransform_;
    GameResult result_;
    GameUI ui_;
#ifdef NEMO_DEV_TOOLS
    GamePhase initialGamePhase_ = GamePhase::kStart;
#endif

    NemoEngine::Vector3 startPlayerPosition_ = {-8.0f, 1.0f, 0.0f};
    NemoEngine::Vector3 bossPlayerPosition_ = {1.0f, 1.0f, 0.0f};
    float bossAreaEntryX_ = 0.0f;

    NemoEngine::Camera camera_;
    CameraController cameraController_;
    BulletManager bulletManager_;

    NemoEngine::CollisionManager collisionManager_;

    GameEnvironment environment_;

    Player player_;
    Boss boss_;
    static constexpr float groundY_ = 0.5f;

    NemoEngine::FogParameters fog_ = { .startDistance = 25.0f, .endDistance = 80.0f };
    NemoEngine::DepthOfFieldParameters dof_ = { .focusDistance = 20.0f,.maxBlurRadius = 6.0f };
};
