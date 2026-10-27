#pragma once
#include <NemoEngine/Graphics/Camera/Camera.h>
#include <limits>

class Player;

struct Rect {
    float left = std::numeric_limits<float>::lowest();
    float right = (std::numeric_limits<float>::max)();
    float bottom = std::numeric_limits<float>::lowest();
    float top = (std::numeric_limits<float>::max)();
};

class CameraController {
public:
    void Initialize(NemoEngine::Camera* camera, Player* target);
    void Update();
    void StartBossBattle();
    void UpdateBossBattle(const NemoEngine::Vector3* focus = nullptr, float lookAngle = 0.0f, float response = 5.0f, float zoom = 1.0f, float heightOffset = 0.0f);
    void SnapToBossBattle();
    NemoEngine::AABB GetBossArea() const;
    void SetMovableArea(const Rect& area) { movableArea_ = area; }

private:
    void SnapTo(NemoEngine::Vector3 position);
    NemoEngine::Vector2 GetViewHalfSize() const;
    void RegisterGlobalVariables();
    void ApplyGlobalVariables();
    void DebugImGui();
    NemoEngine::Camera* camera_ = nullptr;
    Player* target_ = nullptr;
    NemoEngine::Quaternion referenceRotation_ = NemoEngine::QuaternionMath::Identity();
    float height_ = 4.0f;
    float followDistance_ = 15.0f;
    float followMinX_ = -8.0f;
    float bossDistance_ = 18.0f;
    float bossTargetX_ = 6.0f;
    Rect margin_ = {-0.35f, 0.35f, -0.25f, 0.25f};
    Rect movableArea_;
    float followResponse_ = 18.0f;
    float bossResponse_ = 10.0f;
    float bossTransitionTime_ = 0.6f;
    float bossTransitionTimer_ = 0.0f;
    bool isBossTransitioning_ = false;
    NemoEngine::Vector3 bossTransitionStartPosition_;
    float referenceFovY_ = 0.0f;
};
