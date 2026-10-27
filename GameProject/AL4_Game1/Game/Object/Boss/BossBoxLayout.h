#pragma once
#include "Box.h"
#include "BossMotion.h"
#include <array>
#include <string>

inline constexpr size_t kBossBoxCount = 8;

class BossBoxLayout {
public:
    void Initialize(const std::string& groupName, const NemoEngine::Model& model);
    std::array<NemoEngine::Transform, kBossBoxCount>& GetTransforms() { return transforms_; }

    const std::array<NemoEngine::Transform, kBossBoxCount>& GetTransforms() const { return transforms_; }

    // 接続中のBoxをBoss基準の座標で動かす。
    void Start(const std::array<Box, kBossBoxCount>& boxes);
    void Update(std::array<Box, kBossBoxCount>& boxes, float motionTime, float motionTimer, EaseSelect easing = {}, float intervalTime = 0.0f);
    void ApplyGlobalVariables();
    void StoreGlobalVariables();
    void DebugImGui();
    void DrawDebug(const NemoEngine::Transform& boss);

private:
    std::string groupName_;
    std::array<NemoEngine::Transform, kBossBoxCount> transforms_;
    std::array<NemoEngine::Transform, kBossBoxCount> startTransforms_;
#ifdef NEMO_DEV_TOOLS
    NemoEngine::Model previewModel_;
    bool isPreviewVisible_ = false;
    int selectedBoxIndex_ = 0;
#endif
};
