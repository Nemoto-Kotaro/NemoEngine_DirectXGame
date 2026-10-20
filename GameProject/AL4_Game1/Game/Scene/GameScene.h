#pragma once
#include <NemoEngine/NemoEngine.h>
#include "Game/Gameplay/Player.h"
#include "Game/Gameplay/Enemy.h"
#include "Game/Gameplay/ShieldEnemy.h"
#include "Game/Gameplay/MapChipField.h"
#include "Game/Gameplay/CameraController.h"
#include "Game/Gameplay/StageManager.h"
#include "Game/Gameplay/Fade.h"
#include "Game/Gameplay/Effect.h"
#include <list>
#include <vector>

class GameScene : public NemoEngine::BaseScene {
public:
    void CreateHitEffect(NemoEngine::Vector3& position);
    void CreateGuardEffect(NemoEngine::Vector3& position);
private:
    void Initialize() override;
    void Update() override;
    void PostUpdate() override;
    void Draw() override;
    enum class Phase { FadeIn, Play, Death, FadeOut };
    Phase phase_ = Phase::FadeIn;
    NemoEngine::Camera camera_;
    CameraController cameraController_;
    StageManager stageManager_;
    MapChipField map_;
    Fade fade_;
    NemoEngine::Model playerModel_, attackModel_, blockModel_, enemyModel_, shieldModel_;
    NemoEngine::Model hitModel_, guardModel_, particleModel_, skyModel_;
    NemoEngine::Transform skyTransform_;
    std::unique_ptr<Player> player_;
    std::vector<NemoEngine::Transform> blocks_;
    std::list<std::unique_ptr<BaseEnemy>> enemies_;
    std::list<Effect> effects_;
    std::unique_ptr<Effect> deathEffect_;
};
