#pragma once
#include "BossBoxLayout.h"
#include "BossMotion.h"
#include <array>
#include <numbers>

class Boss : public NemoEngine::Object3D {
public:
    enum class State { kRoot, kIntro, kCircleRush, kState2, kState3, kState4, kState5, kState6 };

    static void RegisterGlobalVariables();
    static void ApplyGlobalVariables();
    void Initialize(const NemoEngine::Vector3& position);
    void OnUpdate() override;
    void OnDraw() override;

    NemoEngine::Transform& GetBaseTransform() { return baseTransform_; }
    const NemoEngine::Transform& GetBaseTransform() const { return baseTransform_; }
    std::array<Box, kBossBoxCount>& GetBoxes() { return boxes_; }
    const std::array<Box, kBossBoxCount>& GetBoxes() const { return boxes_; }

    void ChangeState(State nextState);
    bool IsIntroPlaying() const { return state_ == State::kIntro; }
    void SetCamera(NemoEngine::Camera* camera) { camera_ = camera; }
    void SetPlayerTransform(const NemoEngine::Transform* transform) { playerTransform_ = transform; }
    void SetBattleArea(const NemoEngine::AABB& area, float groundY) { battleArea_ = area; battleArea_.min.y = groundY; }

private:
    enum class ReturnPosition { kLeft, kCenter, kRight };
    // 関数ポインタ
    struct StateFunctions {
        void (Boss::*start)();
        void (Boss::*update)();
    };
    static const StateFunctions stateTable_[];
    static void (Boss::*circleRushPhaseTable_[])(float);
    static void (Boss::*state2PhaseTable_[])(float);

    // Root
    void StartRoot();
    void UpdateRoot();

    // 登場演出
    void StartIntro();
    void UpdateIntro();

    // CircleRush
    enum class CircleRushPhase { kSpread, kMove, kReturn };
    void ChangeCircleRushPhase(CircleRushPhase nextPhase, float remainingTime);
    void SpreadCircleRush(float motionTimer);
    void MoveCircleRush(float motionTimer);
    void ReturnCircleRush(float motionTimer);
    void StartCircleRush();
    void UpdateCircleRush();
    void GenerateCircleRushLayout();

    // State2
    enum class State2Phase { kForm, kChaseVertical, kPauseVertical, kWindupVertical, kSlashVertical, kReadyHorizontal, kChaseHorizontal, kPauseHorizontal, kWindupHorizontal, kSlashHorizontal, kAfterSlash, kReturn };
    // State2専用の処理関数
    void ClampState2VerticalHeight();
    void WaitState2(float motionTime, float motionTimer, State2Phase nextPhase);
    void WindupState2(float motionTimer, State2Phase nextPhase);
    void SlashState2(float targetAngle, float motionTimer);
    void RotateState2(float startAngle, float targetAngle, float motionTime, float motionTimer, EaseSelect easing);
    void UpdateState2Facing();
    NemoEngine::Vector3 GetState2SwordTip() const;
    bool ChaseState2(const NemoEngine::Vector3& target);
    void ChangeState2Phase(State2Phase nextPhase, float remainingTime);
    void FormState2(float motionTimer);
    void ChaseVerticalState2(float motionTimer);
    void PauseVerticalState2(float motionTimer);
    void WindupVerticalState2(float motionTimer);
    void SlashVerticalState2(float motionTimer);
    void ReadyHorizontalState2(float motionTimer);
    void ChaseHorizontalState2(float motionTimer);
    void PauseHorizontalState2(float motionTimer);
    void WindupHorizontalState2(float motionTimer);
    void SlashHorizontalState2(float motionTimer);
    void AfterSlashState2(float motionTimer);
    void ReturnState2(float motionTimer);
    void StartState2();
    void UpdateState2();

    // State3
    void StartState3();
    void UpdateState3();

    // State4
    void StartState4();
    void UpdateState4();

    // State5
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
    static inline std::array<NemoEngine::Vector3, 3> returnPositions_ = {NemoEngine::Vector3{0.0f, 4.0f, 0.0f}, NemoEngine::Vector3{6.0f, 4.0f, 0.0f}, NemoEngine::Vector3{12.0f, 4.0f, 0.0f}};
    static inline NemoEngine::Vector3 normalBoxHalfSize_{0.65f, 0.65f, 0.65f};

    // 登場演出
    float introTimer_ = 0.0f;

    // CircleRush
    static inline float circleRushRadius_ = 2.0f;
    static inline float circleRushBlink_ = 1.0f;
    static inline float circleRushSpreadTime_ = 0.6f;
    static inline float circleRushMoveTime_ = 2.0f;
    static inline float circleRushReturnTime_ = 0.6f;
    static inline float circleRushVerticalSpeed_ = 6.0f;
    static inline float circleRushRotationSpeed_ = 1.0f; // PI/秒

    CircleRushPhase circleRushPhase_ = CircleRushPhase::kSpread;
    float circleRushPhaseTimer_ = 0.0f;
    NemoEngine::Transform circleRushStartTransform_;
    NemoEngine::Quaternion circleRushReturnStartRotation_;
    NemoEngine::Vector3 circleRushVelocity_;
    BossBoxLayout circleRushLayout_;

    // State2
    BossBoxLayout state2Layout_;
    State2Phase state2Phase_ = State2Phase::kForm;
    float state2PhaseTimer_ = 0.0f;
    static inline float state2FormTime_ = 0.6f;
    static inline float state2ReturnTime_ = 0.6f;
    static inline float state2WindupTime_ = 0.2f;
    static inline float state2SlashTime_ = 0.15f;
    static inline float state2ReadyTime_ = 0.3f;
    static inline float state2AfterSlashTime_ = 0.3f;
    static inline float state2VerticalMinHeight_ = 4.0f;
    static inline float state2ChaseSpeed_ = 12.0f;
    static inline float state2ArrivalRange_ = 0.1f;
    static inline float state2AimPauseTime_ = 0.2f;
    static inline float state2HorizontalDistance_ = 3.0f;
    static inline float state2WindupAngle_ = 0.1f;
    static inline float state2VerticalAngle_ = -0.5f;
    static inline float state2HorizontalAngle_ = -1.0f;
    NemoEngine::Transform state2StartTransform_;
    NemoEngine::Quaternion state2FacingRotation_;
    NemoEngine::Quaternion state2SwingBaseRotation_;
    NemoEngine::Quaternion state2ReadyStartRotation_;

    // 共通処理
    std::array<NemoEngine::Transform, kBossBoxCount> boxHomeTransforms_;
    std::array<NemoEngine::Quaternion, kBossBoxCount> boxReturnHeadings_;
    std::array<NemoEngine::Transform, kBossBoxCount> boxReturnStartTransforms_;
    std::array<size_t, kBossBoxCount> boxReturnTargetIndices_;
    static inline float returnSpeed_ = 8.0f;
    static inline float returnTurnSpeed_ = 6.0f / std::numbers::pi_v<float>; // PI/秒
    static inline float returnArrivalRange_ = 0.05f;
    static inline float returnInitialAngle_ = 0.25f;
};
