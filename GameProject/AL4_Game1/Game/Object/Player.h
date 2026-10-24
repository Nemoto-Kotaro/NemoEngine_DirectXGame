#pragma once
#include <NemoEngine/NemoEngine.h>

class BulletManager;

class Player : public NemoEngine::Object3D {
public:
    static void RegisterGlobalVariables();
    static void ApplyGlobalVariables();
    void Initialize(BulletManager* bulletManager, const NemoEngine::Vector3& position, float groundY);
    void OnUpdate() override;
    void OnDraw() override;
    const NemoEngine::Vector3& GetVelocity() const { return velocity_; }
    NemoEngine::Vector3 GetHalfSize() const { return {width_ * 0.5f, height_ * 0.5f, width_ * 0.5f}; }
    void ScrollPush(const NemoEngine::Vector3& cameraPosition, float halfWidth, float halfHeight);
    void ScrollPushLeft(float left);

private:
    enum class Dir { kRight, kLeft };
    BulletManager* bulletManager_ = nullptr;
    NemoEngine::Vector3 velocity_{};
    NemoEngine::Vector3 frameMove_{};
    float groundY_ = 0.5f;
    bool isOnGround_ = false;
    Dir dir_ = Dir::kRight;

    static inline float width_ = 0.8f;
    static inline float height_ = 0.8f;
    // 速度は単位/秒、加速度は単位/秒²、減衰は毎秒の指数減衰率。
    static inline float acceleration_ = 21.6f;
    static inline float attenuation_ = 4.354242f;
    static inline float runSpeedLimit_ = 18.0f;
    static inline float gravityAcceleration_ = 90.0f;
    static inline float fallSpeedLimit_ = 24.0f;
    static inline float jumpAcceleration_ = 24.0f;
    static inline float landingAttenuation_ = 0.03f;
    static inline float bulletSpeed_ = 10.0f;
    static inline float rotationSpeed_ = 4.0f;

    void MoveInput();
    void Rotation();
    void Shot();
    void DebugImGui();
    void CorrectMovement();
    NemoEngine::Vector3 GetFacingDirection() const;
};
