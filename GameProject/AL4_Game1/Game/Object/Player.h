#pragma once
#include "Game/System/HitParticles.h"
#include <algorithm>
#include <array>
#include <NemoEngine/NemoEngine.h>
#include <NemoEngine/Particle/ParticleEmitter.h>
#include "PlayerBullet.h"

class BulletManager;
struct CameraArea;

class Player : public NemoEngine::Object3D {
public:
    void UpdateDamageParticles() { damageParticles_.Update(); }
    static constexpr int32_t kMaxHp = 100;
    int32_t GetHp() const { return hp_; }
    float GetChargeRatio() const { return std::clamp(chargeTimer_ / (std::max)(chargeTime_, 0.001f), 0.0f, 1.0f); }
#ifdef NEMO_DEV_TOOLS
    bool IsHpLocked() const { return isHpLocked_; }
    void SetHpLocked(bool isLocked) { isHpLocked_ = isLocked; }
#endif
    static void RegisterGlobalVariables();
    static void ApplyGlobalVariables();
    void Initialize(BulletManager* bulletManager, const NemoEngine::Vector3& position, float groundY);
    void OnUpdate() override;
    void OnDraw() override;
    void OnCollision(const NemoEngine::CollisionInfo& info) override;
    void CancelActions();
    void StartDefeat();
    bool IsDefeatFinished() const { return isExploded_ && defeatTimer_ >= defeatBlinkTime_ + defeatStopTime_ + defeatBurstTime_; }
    void SetCamera(NemoEngine::Camera* camera) { camera_ = camera; }
    const NemoEngine::Vector3& GetVelocity() const { return velocity_; }

    NemoEngine::Vector3 GetHalfSize() const { return {width_ * 0.5f, height_ * 0.5f, width_ * 0.5f}; }

    void ScrollPush(const CameraArea& area);
    void ScrollPushLeft(float left);

private:
    HitParticles damageParticles_;
    void UpdateDefeat();
    bool isDefeating_ = false;
    bool isExploded_ = false;
    float defeatTimer_ = 0.0f;
    static inline float defeatBlinkTime_ = 0.35f;
    static inline float defeatStopTime_ = 0.12f;
    static inline float defeatBurstTime_ = 0.6f;
    int32_t hp_ = kMaxHp;
#ifdef NEMO_DEV_TOOLS
    bool isHpLocked_ = false;
#endif
    enum class Dir { kRight, kLeft };

    BulletManager* bulletManager_ = nullptr;
    NemoEngine::Camera* camera_ = nullptr;
    NemoEngine::Vector3 velocity_{};
    NemoEngine::Vector3 frameMove_{};
    float groundY_ = 0.5f;
    bool isOnGround_ = false;
    static inline int32_t contactDamage_ = 1;
    static inline float knockbackTime_ = 0.25f;
    static inline float damageShakeTime_ = 0.15f;
    static inline NemoEngine::Vector3 damageShakeAmplitude_ = {0.08f, 0.12f, 0.0f};
    static inline float damageShakeFrequency_ = 30.0f;
    static inline float knockbackAngle_ = 0.12f;
    static inline float invincibleTime_ = 1.0f;
    static inline float invincibleBlinkIntervalTime_ = 0.08f;
    float knockbackTimer_ = 0.0f;
    float invincibleTimer_ = 0.0f;
    NemoEngine::Model invincibleFlashModel_;
    float knockbackDirection_ = 1.0f;
    Dir dir_ = Dir::kRight;

    // Offset・距離はそのまま座標の単位で指定する。回転はPI単位。
    std::array<NemoEngine::Model, 2> armModels_;
    std::array<NemoEngine::Model, 2> armFlashModels_;
    std::array<NemoEngine::Transform, 2> armTransforms_;
    std::array<NemoEngine::Transform, 2> armRecoilTargetTransforms_;
    std::array<NemoEngine::Transform, 2> armRecoilStartTransforms_;
    NemoEngine::Vector3 armBodyPosition_;
    float armRecoilTimer_ = 0.0f;
    float armShotPoseRatio_ = 0.0f;
    static inline float modelRadius_ = 0.48f;
    static inline float bodyScale_ = 1.0f;
    static inline NemoEngine::Vector3 bodyOffset_{};
    static inline float armScale_ = 1.0f;
    static inline float armFollowResponse_ = 12.0f;
    static inline float armMaxLag_ = 0.288f;
    static inline float armRecoilDistance_ = 0.288f;
    static inline float armRecoilTime_ = 0.22f;
    static inline float armRecoilHoldTime_ = 0.12f;
    static inline float armRecoilReturnTime_ = 0.25f;
    static inline std::array<NemoEngine::Vector3, 2> armOffsets_ = {NemoEngine::Vector3{-0.528f, -0.072f, 0.0f}, NemoEngine::Vector3{0.528f, -0.072f, 0.0f}};
    static inline std::array<NemoEngine::Vector3, 2> armRotations_{};
    static inline std::array<NemoEngine::Vector3, 2> armChargeOffsets_ = {NemoEngine::Vector3{-0.24f, 0.0f, -0.168f}, NemoEngine::Vector3{0.24f, 0.0f, -0.168f}};
    static inline std::array<NemoEngine::Vector3, 2> armChargeRotations_ = {NemoEngine::Vector3{-0.25f, 0.0f, 0.0f}, NemoEngine::Vector3{-0.25f, 0.0f, 0.0f}};
    static inline std::array<NemoEngine::Vector3, 2> armMoveOffsets_ = {NemoEngine::Vector3{0.0f, 0.0f, -0.216f}, NemoEngine::Vector3{0.0f, 0.0f, -0.216f}};
    static inline std::array<NemoEngine::Vector3, 2> armMoveRotations_ = {NemoEngine::Vector3{0.15f, 0.0f, 0.0f}, NemoEngine::Vector3{0.15f, 0.0f, 0.0f}};
    static inline std::array<NemoEngine::Vector3, 2> armRecoilOffsets_{};
    void UpdateArms(bool isReset = false);
    NemoEngine::Transform GetBodyTransform() const;

    static inline float width_ = 0.8f;
    static inline float height_ = 0.8f;
    // 速度は単位/秒、重力加速度は単位/秒²。
    static inline float runSpeedLimit_ = 6.0f;
    static inline float gravityAcceleration_ = 40.0f;
    static inline float fallSpeedLimit_ = 16.0f;
    static inline float jumpSpeed_ = 20.0f;
    static inline float bulletSpeed_ = 10.0f;
    static inline float rotationSpeed_ = 4.0f;

    //ジャンプ二段目
    bool canDoubleJump_ = true;
    static inline float doubleJumpSpeed_ = 16.0f;

    // 射撃の調整値
    static inline float chargeTime_ = 1.0f;
    static inline float chargeJumpMultiplier_ = 0.65f;
    static inline float chargeMoveMultiplier_ = 0.65f;
    static inline float shotCooldownTime_ = 0.15f;
    static inline int32_t bulletDamage_ = 1;
    static inline int32_t chargedBulletDamage_ = 3;
    static inline float bulletScale_ = 1.0f;
    static inline float chargedBulletScale_ = 2.0f;

    // 射撃の現在値
    float chargeTimer_ = 0.0f;
    float shotCooldownTimer_ = 0.0f;
    bool isCharging_ = false;

    NemoEngine::ParticleEmitter chargeParticles_{96};
    NemoEngine::Model chargeCircle_;
    std::unique_ptr<PlayerBullet> chargingBullet_;
    NemoEngine::Vector3 previousChargePosition_{};
    NemoEngine::Vector3 chargeCirclePosition_{};
    float chargeCircleFadeTimer_ = 0.0f;
    float chargeCirclePulseTimer_ = 0.0f;
    static inline float chargeEffectFadeTime_ = 0.15f;
    float chargeParticleTimer_ = 0.0f;
    float chargeEffectTimer_ = 0.0f;
    float chargeBallGrowthTimer_ = 0.0f;
    static inline float chargeParticleRadius_ = 1.1f;
    static inline float chargeParticleLifeTime_ = 0.35f;
    static inline float chargeParticleIntervalTime_ = 0.035f;
    static inline float chargeParticleSize_ = 0.06f;
    static inline float chargeCircleSize_ = 2.2f;
    static inline float chargeCirclePulseTime_ = 0.8f;
    static inline NemoEngine::Vector3 chargeEffectOffset_{1.0f, 0.0f, 0.0f};
    static inline float chargeBallSize_ = 1.0f;
    static inline float chargeBallGrowthTime_ = 0.12f;
    static inline float chargeParticleOrbitSpeed_ = 3.0f;
    static inline float chargeCircleAlpha_ = 0.2f;
    void UpdateChargeEffect();
    NemoEngine::Vector3 GetChargePosition() const;

    NemoEngine::ParticleEmitter jumpSmoke_{64};
    NemoEngine::Model jumpSmokeModel_;
    NemoEngine::Model jumpRingModel_;
    NemoEngine::Vector3 jumpRingPosition_{};
    float jumpRingTimer_ = 0.0f;
    static inline float jumpRingTime_ = 0.2f;
    static inline float jumpRingSize_ = 1.8f;
    static inline float jumpRingAspect_ = 0.65f;
    static inline float jumpBillboardTilt_ = 0.12f; // PI単位。
    static inline float jumpSmokeLifeTime_ = 0.4f;
    static inline float jumpSmokeSize_ = 0.4f;
    static inline float jumpSmokeSpeed_ = 1.0f;
    static inline float jumpSmokeAlpha_ = 0.3f;
    static inline int32_t jumpSmokeCount_ = 8;
    void StartJumpEffect(bool isAirJump);

    void MoveInput();
    void Rotation();
    void Shot();
    void UpdateShot(bool isPressed, float deltaTime);
    void FireBullet(bool isCharged);
    void DebugImGui();
    void CorrectMovement();
    NemoEngine::Vector3 GetFacingDirection() const;
};
