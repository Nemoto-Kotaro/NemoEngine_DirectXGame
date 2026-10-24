#pragma once
#include "Box.h"
#include "BossMotion.h"
#include <array>

inline constexpr size_t kBossBoxCount = 8;

class Boss : public NemoEngine::Object3D {
public:
    enum class State { kRoot, kIntro, kState1, kState2, kState3, kState4, kState5, kState6 };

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

private:
    // 関数ポインタ
    struct StateFunctions {
        void (Boss::*start)();
        void (Boss::*update)();
    };
    static const StateFunctions stateTable_[];
    static void (Boss::*state1PhaseTable_[])(float);

    // Root
    void StartRoot();
    void UpdateRoot();

    // 登場演出
    void StartIntro();
    void UpdateIntro();

    // State1
    enum class State1Phase { kSpread, kMove, kReturn };
    void ChangeState1Phase(State1Phase nextPhase, float remainingTime);
    void SpreadState1(float motionTimer);
    void MoveState1(float motionTimer);
    void ReturnState1(float motionTimer);
    void StartState1();
    void UpdateState1();

    // State2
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

    void LerpBoxPositions(const std::array<NemoEngine::Vector3, kBossBoxCount>& start, const std::array<NemoEngine::Vector3, kBossBoxCount>& target, float motionTime, float motionTimer, EaseSelect easing);


    // 共通処理
    void RegisterGlobalVariables();
    void ApplyGlobalVariables();
    void AssignBoxReturnTargets(const NemoEngine::Transform& returnBossTransform);
    void StartBoxReturn();
    bool UpdateBoxReturn(float deltaTime);


    
    // デバッグ
    void DebugImGui();

    // 基本処理
    State state_ = State::kRoot;
    NemoEngine::Camera* camera_ = nullptr;
    NemoEngine::Transform baseTransform_;
    std::array<Box, kBossBoxCount> boxes_;

    // 登場演出
    float introTimer_ = 0.0f;

    // State1
    float state1Radius_ = 2.0f;
    float state1SpreadTime_ = 0.6f;
    float state1MoveTime_ = 2.0f;
    float state1ReturnTime_ = 0.6f;
    float state1LeftX_ = 0.0f;
    float state1RightX_ = 12.0f;
    float state1BottomY_ = 3.0f;
    float state1TopY_ = 7.0f;
    float state1VerticalSpeed_ = 6.0f;
    float state1RotationSpeed_ = 3.1415927f;

    State1Phase state1Phase_ = State1Phase::kSpread;
    float state1PhaseTimer_ = 0.0f;
    float state1TargetX_ = 0.0f;
    NemoEngine::Transform state1StartTransform_;
    NemoEngine::Quaternion state1ReturnStartRotation_;
    std::array<NemoEngine::Vector3, kBossBoxCount> state1StartPositions_;
    std::array<NemoEngine::Vector3, kBossBoxCount> state1CirclePositions_;

    // 共通処理
    std::array<NemoEngine::Transform, kBossBoxCount> boxHomeTransforms_;
    std::array<NemoEngine::Quaternion, kBossBoxCount> boxReturnHeadings_;
    std::array<size_t, kBossBoxCount> boxReturnTargetIndices_;
    float returnSpeed_ = 8.0f;
    float returnTurnSpeed_ = 6.0f;
    float returnArrivalRange_ = 0.05f;
    float returnInitialAngle_ = 0.25f;
};
