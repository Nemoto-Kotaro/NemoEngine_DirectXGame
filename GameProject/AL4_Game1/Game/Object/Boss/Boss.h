#pragma once
#include "BossBoxLayout.h"
#include "BossMotion.h"
#include "Game/System/HitParticles.h"
#include <array>
#include <numbers>

class Boss : public NemoEngine::Object3D {
public:
    static constexpr int32_t kMaxHp = 100;
    int32_t GetHp() const { return hp_; }
    bool IsDamageFlashing() const { return damageFlashTimer_ > 0.0f; }
#ifdef NEMO_DEV_TOOLS
    bool IsHpLocked() const { return isHpLocked_; }
    void SetHpLocked(bool isLocked) { isHpLocked_ = isLocked; }
#endif
    enum class State { kRoot, kIntro, kCircleRush, kSlash, kCubeCannon, kState4, kState5, kState6, kDefeat };

    bool IsDefeatFinished() const { return isDefeatFinished_; }

    static void RegisterGlobalVariables();
    static void ApplyGlobalVariables();
    void Initialize(const NemoEngine::Vector3& position);
    void TakeDamage(int32_t damage, bool isCharged, const NemoEngine::Vector3& hitPosition);
    void OnUpdate() override;
    void OnDraw() override;

    NemoEngine::Transform& GetBaseTransform() { return baseTransform_; }

    const NemoEngine::Transform& GetBaseTransform() const { return baseTransform_; }

    std::array<Box, kBossBoxCount>& GetBoxes() { return boxes_; }

    const std::array<Box, kBossBoxCount>& GetBoxes() const { return boxes_; }

    void ChangeState(State nextState);
    State GetState() const { return state_; }

    bool IsIntroPlaying() const { return state_ == State::kIntro; }

    struct CameraMotion {
        NemoEngine::Vector3 focus;
        float lookAngle = 0.06f;
        float response = 5.0f;
        float zoom = 1.0f;
        float heightOffset = 0.0f;
    };

    bool GetCameraMotion(CameraMotion& motion) const;

    void SetCamera(NemoEngine::Camera* camera) { camera_ = camera; }

    void SetPlayerTransform(const NemoEngine::Transform* transform) { playerTransform_ = transform; }

    void SetBattleArea(const NemoEngine::AABB& area, float groundY) { battleArea_ = area; battleArea_.min.y = groundY; }

private:
    HitParticles hitParticles_;
    void StartDefeat();
    void UpdateDefeat();
    float defeatTimer_ = 0.0f;
    bool isDefeatFinished_ = false;
    std::array<NemoEngine::Vector3, kBossBoxCount> defeatVelocities_;
    std::array<bool, kBossBoxCount> defeatOutside_{};

    int32_t hp_ = kMaxHp;
    float damageFlashTimer_ = 0.0f;
    static inline float unchargedDamageFlashTime_ = 0.07f;
    static inline float chargedDamageFlashTime_ = 0.12f;
    static inline float chargedDamageShakeTime_ = 0.1f;
    static inline NemoEngine::Vector3 chargedDamageShakeAmplitude_ = {0.04f, 0.06f, 0.0f};
    static inline float chargedDamageShakeFrequency_ = 35.0f;
#ifdef NEMO_DEV_TOOLS
    bool isHpLocked_ = false;
#endif
    enum class ReturnPosition { kLeft, kRight };

    // 関数ポインタ
    struct StateFunctions {
        void (Boss::*start)();
        void (Boss::*update)();
    };

    static const StateFunctions stateTable_[];
    static void (Boss::*circleRushPhaseTable_[])(float);
    static void (Boss::*slashTypeTable_[])(float);
    static void (Boss::*state4PhaseTable_[])(float);

    // Root
    void StartRoot();
    void UpdateRoot();

    // 登場演出
    void StartIntro();
    void UpdateIntro();

    // CircleRush
    enum class CircleRushPhase { kSpread, kMove, kReturn };

    void ChangeCircleRushPhase(CircleRushPhase nextPhase, float motionTimer);
    void SpreadCircleRush(float motionTimer);
    void MoveCircleRush(float motionTimer);
    void ReturnCircleRush(float motionTimer);
    void StartCircleRush();
    void UpdateCircleRush();
    void GenerateCircleRushLayout();

    // Slash
    enum class SlashType { kVertical, kHorizontal };

    enum class SlashState { kForm, kReady, kChase, kPause, kWindup, kSwing, kRecovery, kReturn };

    void ChangeSlashState(SlashState nextState, float motionTimer);
    void StartSlash();
    void UpdateSlash();
    void VerticalSlash(float motionTimer);
    void HorizontalSlash(float motionTimer);

    // CubeCannon
    enum class CubeCannonState { kRise, kWaitAbove, kFall, kWaitLoad, kLoad, kCharge, kCloseRing, kWaitProjectiles, kReturn };

    struct CubeCannonShotSettings {
        float loadWaitTime = 0.3f;
        float loadTime = 0.5f;
        float loadDistance = 0.8f;
        float chargeTime = 0.6f;
        float chargeAmplitude = 0.12f;
        float chargePeriodTime = 0.06f;
        float aimResponse = 5.0f;
        float chargeRadius = 3.2f;
        float closeTime = 0.12f;
        float shotSpeed = 30.0f;
        float shotClearance = 0.15f;
        float shotExitMargin = 1.0f;
    };

    struct CubeCannonProjectile {
        NemoEngine::Vector3 velocity;
        size_t settingsIndex = 0;
        bool isFired = false;
        bool isOutside = false;
        bool isShotLeft = false;
    };

    // 開始・全体更新
    void StartCubeCannon();
    void UpdateCubeCannon();

    // 発射側
    void ChangeCubeCannonState(CubeCannonState nextState, float motionTimer);
    void UpdateCubeCannonLauncher(float motionTimer);
    void UpdateCubeCannonRing();

    // 発射済みの弾
    void UpdateCubeCannonProjectiles();
    void PlaceCubeCannonProjectilesAbove();

    // State4
    enum class State4Phase { kRise, kAppear, kReturn };

    void ChangeState4Phase(State4Phase nextPhase, float motionTimer);
    void RiseState4(float motionTimer);
    void AppearState4(float motionTimer);
    void ReturnState4(float motionTimer);
    void StartState4();
    void UpdateState4();

    // State5
    enum class State5Phase { kForm, kCharge, kWindup, kRush, kTurn, kReturn };

    void ChangeState5Phase(State5Phase nextPhase, float motionTimer);
    void StartState5();
    void UpdateState5();

    // State6
    void StartState6();
    void UpdateState6();



    // 共通処理
    void UpdateHomeTransforms();
    ReturnPosition GetNearestReturnPosition() const;
    ReturnPosition GetBehindReturnPosition(const NemoEngine::Vector3& playerPosition) const;
    void BeginBoxReturn(ReturnPosition position, NemoEngine::Transform target);
    void AssignBoxReturnTargets(const NemoEngine::Transform& returnBossTransform);
    void StartBoxReturn();
    bool UpdateBoxReturn(float deltaTime, float motionTime, float motionTimer);


    
    // デバッグ
    void DebugImGui();

    // 基本処理
    State state_ = State::kRoot;
    NemoEngine::Camera* camera_ = nullptr;
    const NemoEngine::Transform* playerTransform_ = nullptr;
    NemoEngine::AABB battleArea_{{-7.0f, 0.5f, 0.0f}, {19.0f, 11.0f, 0.0f}};
    NemoEngine::Transform baseTransform_;
    std::array<Box, kBossBoxCount> boxes_;

    // 待機・帰還位置
    ReturnPosition returnPosition_ = ReturnPosition::kRight;
    static inline std::array<NemoEngine::Vector3, 2> returnPositions_ = {NemoEngine::Vector3{0.0f, 4.0f, 0.0f}, NemoEngine::Vector3{12.0f, 4.0f, 0.0f}};
    static inline NemoEngine::Vector3 normalBoxHalfSize_{0.65f, 0.65f, 0.65f};
    static inline float normalBossWaveAmplitude_ = 0.15f;
    static inline float normalBossWavePeriodTime_ = 3.0f;
    static inline float normalWaveAmplitude_ = 0.08f;
    static inline float normalWavePeriodTime_ = 2.0f;
    static inline float normalWavePhaseStep_ = 0.25f;
    float rootTimer_ = 0.0f;
    float normalWaveTimer_ = 0.0f;
    static inline float normalWaveBlendTime_ = 0.3f;
    float normalWaveBlendTimer_ = 0.0f;
    std::array<float, kBossBoxCount> boxWaveBlendTimers_{};
    bool isBoxReturning_ = false;
    static inline float normalWaitTime_ = 1.0f;
    static constexpr std::array<State, 5> kActionOrder = {State::kCircleRush, State::kSlash, State::kCubeCannon, State::kState4, State::kState5};
    size_t nextActionIndex_ = 0;
    std::array<State, 2> previousActions_ = {State::kRoot, State::kRoot};
#ifdef NEMO_DEV_TOOLS
    bool isRootWaiting_ = false;
#endif

    // 登場演出
    enum class IntroPhase { kWait, kRise, kSpin, kSettle };
    IntroPhase introPhase_ = IntroPhase::kWait;
    float introTimer_ = 0.0f;
    NemoEngine::Transform introTargetTransform_;
    NemoEngine::Vector3 introStackPosition_;
    std::array<NemoEngine::Transform, kBossBoxCount> introStackTransforms_;
    static inline float introWaitTime_ = 0.4f;
    static inline float introRiseTime_ = 0.9f;
    static inline float introRiseIntervalTime_ = 0.04f;
    static inline float introSpinTime_ = 1.4f;
    static inline float introSettleTime_ = 0.4f;
    static inline float introSpreadScale_ = 1.8f;
    static inline float introRotationAngle_ = 2.0f; // PI単位。

    // CircleRush
    static inline float circleRushRadius_ = 2.0f;
    static inline float circleRushBlink_ = 1.0f;
    static inline float circleRushSpreadTime_ = 0.6f;
    static inline float circleRushSpreadIntervalTime_ = 0.06f;
    static inline float circleRushStartHeightOffset_ = 1.0f;
    static inline float circleRushMoveTime_ = 2.0f;
    static inline float circleRushReturnTime_ = 0.6f;
    static inline float circleRushVerticalSpeed_ = 6.0f;
    static inline float circleRushShakeTime_ = 0.2f;
    static inline NemoEngine::Vector3 circleRushShakeAmplitude_ = {0.12f, 0.18f, 0.0f};
    static inline float circleRushShakeFrequency_ = 30.0f;
    static inline float circleRushRotationSpeed_ = 1.0f; // PI/秒

    CircleRushPhase circleRushPhase_ = CircleRushPhase::kSpread;
    float circleRushPhaseTimer_ = 0.0f;
    NemoEngine::Transform circleRushStartTransform_;
    NemoEngine::Quaternion circleRushReturnStartRotation_;
    NemoEngine::Vector3 circleRushVelocity_;
    BossBoxLayout circleRushLayout_;

    // Slash
    BossBoxLayout slashLayout_;
    SlashType slashType_ = SlashType::kVertical;
    SlashState slashState_ = SlashState::kForm;
    float slashStateTimer_ = 0.0f;
    float currentSlashChaseSpeed_ = 0.0f;
    static inline float slashFormTime_ = 0.6f;
    static inline float slashReturnTime_ = 0.6f;
    static inline float slashVerticalWindupTime_ = 0.2f;
    static inline float slashHorizontalWindupTime_ = 0.2f;
    static inline float slashVerticalSwingTime_ = 0.15f;
    static inline float slashVerticalRecoveryTime_ = 0.3f;
    static inline float slashHorizontalSwingTime_ = 0.15f;
    static inline float slashVerticalShakeTime_ = 0.2f;
    static inline float slashHorizontalShakeTime_ = 0.2f;
    static inline NemoEngine::Vector3 slashVerticalShakeAmplitude_ = {0.12f, 0.18f, 0.0f};
    static inline NemoEngine::Vector3 slashHorizontalShakeAmplitude_ = {0.12f, 0.18f, 0.0f};
    static inline float slashVerticalShakeFrequency_ = 30.0f;
    static inline float slashHorizontalShakeFrequency_ = 30.0f;
    static inline float slashReadyTime_ = 0.3f;
    static inline float slashRecoveryTime_ = 0.3f;
    static inline float slashVerticalMinHeight_ = 4.0f;
    static inline float slashVerticalChaseSpeed_ = 12.0f;
    static inline float slashHorizontalChaseSpeed_ = 12.0f;
    static inline float slashVerticalChaseTime_ = 1.5f;
    static inline float slashHorizontalChaseTime_ = 1.5f;
    static inline float slashVerticalChaseAcceleration_ = 24.0f;
    static inline float slashHorizontalChaseAcceleration_ = 24.0f;
    static inline float slashArrivalRange_ = 0.1f;
    static inline float slashVerticalAimPauseTime_ = 0.2f;
    static inline float slashHorizontalAimPauseTime_ = 0.2f;
    static inline float slashHorizontalDistance_ = 3.0f;
    static inline float slashVerticalWindupAngle_ = 0.1f;
    static inline float slashHorizontalWindupAngle_ = 0.1f;
    static inline float slashVerticalAngle_ = -0.5f;
    static inline float slashHorizontalAngle_ = -1.0f;
    NemoEngine::Transform slashStartTransform_;
    NemoEngine::Quaternion slashFacingRotation_;
    bool isSlashLeft_ = false;
    NemoEngine::Quaternion slashSwingBaseRotation_;
    NemoEngine::Quaternion slashReadyStartRotation_;

    // CubeCannon
    static inline float cubeCannonCameraLookAngle_ = 0.06f;
    static inline float cubeCannonCameraResponse_ = 5.0f;
    static inline float cubeCannonCameraReturnResponse_ = 10.0f;
    static inline float cubeCannonRadius_ = 2.0f;
    static inline float cubeCannonHeight_ = 4.0f;
    static inline float cubeCannonRotationSpeed_ = 0.5f; // PI/秒
    static inline float cubeCannonRearDistance_ = 3.5f;
    static inline float cubeCannonRearSpacing_ = 1.2f;
    static inline float cubeCannonFormTime_ = 0.8f;
    static inline float cubeCannonRiseTime_ = 0.35f;
    static inline float cubeCannonWaitTime_ = 0.1f;
    static inline float cubeCannonFallTime_ = 0.45f;
    static inline float cubeCannonFlyHeight_ = 8.0f;
    static inline float cubeCannonWaveAmplitude_ = 0.2f;
    static inline float cubeCannonWavePeriodTime_ = 2.0f;
    static inline std::array<CubeCannonShotSettings, 3> cubeCannonShotSettings_;
    static inline float cubeCannonReturnTime_ = 0.6f;
    static inline NemoEngine::Vector3 cubeCannonGatherOffset_{3.0f, 8.0f, 0.0f};
    static inline float cubeCannonGatherSpacing_ = 1.0f;
    float currentCubeCannonRadius_ = 2.0f;
    float cubeCannonChargeStartRadius_ = 2.0f;
    size_t cubeCannonShotIndex_ = 0;
    std::array<CubeCannonProjectile, 3> cubeCannonProjectiles_;
    NemoEngine::Transform cubeCannonStartTransform_;
    float cubeCannonTimer_ = 0.0f;
    CubeCannonState cubeCannonState_ = CubeCannonState::kRise;
    float cubeCannonStateTimer_ = 0.0f;
    std::array<NemoEngine::Transform, 5> cubeCannonRingStartTransforms_;
    std::array<NemoEngine::Vector3, 3> cubeCannonRearStartPositions_;
    std::array<NemoEngine::Vector3, 3> cubeCannonRearTargetPositions_;
    size_t cubeCannonLoadedBoxIndex_ = 5;
    float cubeCannonFrontSign_ = 1.0f;
    NemoEngine::Transform cubeCannonLoadStartTransform_;
    NemoEngine::Vector3 cubeCannonChargeShakeOffset_;

    // State4
    static inline float state4RiseIntervalTime_ = 0.1f;
    static inline float state4RiseTime_ = 0.35f;
    static inline float state4RiseHeight_ = 8.0f;
    static inline float state4AppearIntervalTime_ = 0.15f;
    static inline float state4DescendTime_ = 0.4f;
    static inline float state4ChargeTime_ = 0.5f;
    static inline float state4DropTime_ = 0.15f;
    static inline float state4BounceUpSpeed_ = 4.0f;
    static inline float state4BounceZVelocity_ = -4.0f;
    static inline float state4BounceGravityAcceleration_ = 20.0f;
    static inline float state4ShakeTime_ = 0.15f;
    static inline NemoEngine::Vector3 state4ShakeAmplitude_ = {0.08f, 0.18f, 0.0f};
    static inline float state4ShakeFrequency_ = 30.0f;
    static inline float state4ReturnTime_ = 0.5f;
    static inline float state4SpinSpeed_ = 12.0f;
    static inline float state4UpperInset_ = 0.5f;
    static inline float state4OutsideMargin_ = 1.0f;
    static inline float state4CameraLookAngle_ = 0.06f;
    static inline float state4CameraResponse_ = 5.0f;
    static inline float state4CameraZoom_ = 1.25f;
    static inline float state4CameraHeightOffset_ = 0.0f;
    State4Phase state4Phase_ = State4Phase::kRise;
    float state4Timer_ = 0.0f;
    std::array<size_t, kBossBoxCount> state4BoxOrder_;
    std::array<NemoEngine::Vector3, kBossBoxCount> state4StartPositions_;
    std::array<NemoEngine::Quaternion, kBossBoxCount> state4StartRotations_;
    std::array<size_t, kBossBoxCount> state4AppearOrder_;
    std::array<NemoEngine::Vector3, kBossBoxCount> state4AppearPositions_;
    std::array<NemoEngine::Vector3, kBossBoxCount> state4BounceStartPositions_;
    std::array<bool, kBossBoxCount> isState4Bouncing_;
    std::array<bool, kBossBoxCount> isState4Outside_;

    // State5
    BossBoxLayout state5Layout_;
    State5Phase state5Phase_ = State5Phase::kForm;
    float state5Timer_ = 0.0f;
    float state5Direction_ = -1.0f;
    float state5RotationDirection_ = 1.0f;
    bool isState5SecondRush_ = false;
    NemoEngine::Transform state5StartTransform_;
    NemoEngine::Transform state5PhaseStartTransform_;
    NemoEngine::Vector3 state5RushTarget_;
    static inline float state5FormTime_ = 0.6f;
    static inline float state5ChargeTime_ = 0.5f;
    static inline float state5TurnTime_ = 0.25f;
    static inline float state5WindupTime_ = 0.2f;
    static inline float state5RushAcceleration_ = 120.0f;
    static inline float state5BrakeDistance_ = 3.0f;
    static inline float state5BrakeEndSpeed_ = 0.0f;
    float state5BrakeStartSpeed_ = 0.0f;
    float state5BrakeStartDistance_ = 0.0f;
    bool isState5Braking_ = false;
#ifdef NEMO_DEV_TOOLS
    bool isState5GuideVisible_ = true;
    bool isCenterLineVisible_ = true;
#endif
    float currentState5RushSpeed_ = 0.0f;
    static inline float state5ReturnTime_ = 0.6f;
    static inline float state5RotationSpeed_ = 4.0f;
    static inline float state5ShakeStrength_ = 0.002f;
    static inline float state5ShakeFrequency_ = 30.0f;
    float state5ShakeTimer_ = 0.0f;
    static inline float state5WindupDistance_ = 0.8f;
    static inline float state5ExitMargin_ = 1.0f;
    static inline float state5Radius_ = 2.5f;
    static inline NemoEngine::Vector3 state5LeftRushPosition_ = {0.0f, 4.0f, 0.0f};
    static inline NemoEngine::Vector3 state5RightRushPosition_ = {12.0f, 4.0f, 0.0f};

    // 共通処理
    std::array<NemoEngine::Transform, kBossBoxCount> boxHomeTransforms_;
    std::array<NemoEngine::Quaternion, kBossBoxCount> boxReturnHeadings_;
    std::array<NemoEngine::Transform, kBossBoxCount> boxReturnStartTransforms_;
    std::array<size_t, kBossBoxCount> boxReturnTargetIndices_;
    static inline float returnSpeed_ = 8.0f;
    static inline float returnTurnSpeed_ = 6.0f / std::numbers::pi_v<float>; // PI/秒
    static inline float returnArrivalRange_ = 0.05f;
    static inline float returnStartAngle_ = 0.25f;
};
