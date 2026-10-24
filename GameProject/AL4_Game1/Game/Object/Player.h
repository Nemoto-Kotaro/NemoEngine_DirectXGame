#pragma once
#include <NemoEngine/NemoEngine.h>

class BulletManager;
struct CameraArea;

class Player : public NemoEngine::Object3D {
public:
    static void RegisterGlobalVariables();
    static void ApplyGlobalVariables();
    void Initialize(BulletManager* bulletManager, const NemoEngine::Vector3& position, float groundY);
    void OnUpdate() override;
    void OnDraw() override;
    const NemoEngine::Vector3& GetVelocity() const { return velocity_; }
    NemoEngine::Vector3 GetHalfSize() const { return {width_ * 0.5f, height_ * 0.5f, width_ * 0.5f}; }
    void ScrollPush(const CameraArea& area);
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
    // 速度は単位/秒、重力加速度は単位/秒²。
    static inline float runSpeedLimit_ = 6.0f;
    static inline float gravityAcceleration_ = 90.0f;
    static inline float fallSpeedLimit_ = 24.0f;
    static inline float jumpAcceleration_ = 24.0f;
    static inline float bulletSpeed_ = 10.0f;
    static inline float rotationSpeed_ = 4.0f;

    // 射撃の調整値
    static inline float chargeTime_ = 1.0f;
    static inline float shotCooldownTime_ = 0.15f;
    static inline int32_t bulletDamage_ = 1;
    static inline int32_t chargedBulletDamage_ = 3;
    static inline float bulletScale_ = 1.0f;
    static inline float chargedBulletScale_ = 2.0f;

    // 射撃の現在値
    float chargeTimer_ = 0.0f;
    float shotCooldownTimer_ = 0.0f;
    bool isCharging_ = false;
    bool isShotPressed_ = false;

    void MoveInput();
    void Rotation();
    void Shot();
    void UpdateShot(bool isPressed, float deltaTime);
    void FireBullet(bool isCharged);
    void DebugImGui();
    void CorrectMovement();
    NemoEngine::Vector3 GetFacingDirection() const;
};
