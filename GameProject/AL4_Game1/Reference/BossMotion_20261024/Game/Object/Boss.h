#pragma once
#include "Box.h"
#include "Game/System/BossMotion.h"
#include <map>

class Boss : public NemoEngine::Object3D {
public:
    enum class State { Root, Action, Preview };
    void Initialize();
    void OnUpdate() override;
    void OnDraw() override;
    NemoEngine::Transform& GetBaseTransform() { return baseTransform_; }
    const NemoEngine::Transform& GetBaseTransform() const { return baseTransform_; }
    const std::array<Box, kBossBoxCount>& GetBoxes() const { return boxes_; }
    bool PlayAction(size_t index);

private:
    bool LoadData();
    void ResetPose();
    BossBasePose CapturePose() const;
    void ApplyPose(const BossBasePose& pose);
    bool StartMotion(const std::string& name);
    void EnterRoot();
    void ApplyVisualTransforms();
    void DebugImGui();

    NemoEngine::Transform baseTransform_;
    std::array<Box, kBossBoxCount> boxes_;
    BossSettings settings_;
    std::map<std::string, BossMotion> motions_;
    BossMotionPlayer motionPlayer_;
    State state_ = State::Root;
    size_t actionIndex_ = 0;
    size_t nextActionIndex_ = 0;
    size_t phaseIndex_ = 0;
    float rootTimer_ = 0.0f;
    bool isInitialized_ = false;
    bool hasMotion_ = false;
    bool isPaused_ = false;
#ifdef USE_IMGUI
    bool isCenterVisible_ = true;
    bool isSelectedBoxHighlighted_ = true;
    int selectedBox_ = -1;
    std::string selectedMotion_ = "return";
    BossBasePose previewStartPose_;
    char newMotionName_[128] = {};
    std::string editorStatus_;
#endif
};
