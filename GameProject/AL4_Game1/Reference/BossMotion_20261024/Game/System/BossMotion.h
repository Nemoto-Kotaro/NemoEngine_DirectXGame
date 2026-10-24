#pragma once
#include <NemoEngine/Math/Transform/Transform.h>
#include <array>
#include <filesystem>
#include <string>
#include <vector>

inline constexpr size_t kBossBoxCount = 8;

struct BossMotionTransform {
    NemoEngine::Vector3 position{};
    NemoEngine::Vector3 rotationDegrees{};
    NemoEngine::Vector3 scale{1.0f, 1.0f, 1.0f};
};

struct BossPositionEffect {
    bool isEnabled = false;
    NemoEngine::Vector3 amplitude{};
    NemoEngine::Vector3 frequency{1.0f, 1.0f, 1.0f};
    NemoEngine::Vector3 phaseDegrees{};
};

struct BossMotionTrack {
    bool isEnabled = true;
    BossMotionTransform target;
    BossPositionEffect shake;
    BossPositionEffect wave;
};

struct BossBoxMotion : BossMotionTrack {
    bool isParented = true;
};

struct BossMotion {
    float motionTime = 1.0f;
    bool isSmooth = true;
    BossMotionTrack boss;
    std::array<BossBoxMotion, kBossBoxCount> boxes;
};

struct BossAction {
    std::string name = "Action";
    std::array<std::string, 3> motions{"form", "move", "return"};
};

struct BossSettings {
    std::string initialMotion = "return";
    float rootWaitTime = 1.0f;
    bool isAutoPlay = false;
    std::vector<BossAction> actions{BossAction{}};
};

struct BossBasePose {
    NemoEngine::Transform boss;
    std::array<NemoEngine::Transform, kBossBoxCount> boxes;
    std::array<bool, kBossBoxCount> isParented{true, true, true, true, true, true, true, true};
};

namespace BossMotionIO {
    std::filesystem::path Directory();
    bool IsValidName(const std::string& name);
    bool LoadMotion(const std::filesystem::path& path, BossMotion& motion);
    bool SaveMotion(const std::filesystem::path& path, const BossMotion& motion);
    bool LoadSettings(const std::filesystem::path& path, BossSettings& settings);
    bool SaveSettings(const std::filesystem::path& path, const BossSettings& settings);
}

// 時間管理とBaseの補間。Shake / WaveはBaseに書き戻さない。
class BossMotionPlayer {
public:
    void Start(const BossMotion& motion, const BossBasePose& current);
    BossBasePose Update(float deltaTime);
    BossBasePose Sample(float seconds) const;
    NemoEngine::Vector3 PositionOffset(const BossMotionTrack& track) const;
    bool IsFinished() const { return motionTimer_ >= motion_.motionTime; }
    float GetMotionTimer() const { return motionTimer_; }
    const BossMotion& GetMotion() const { return motion_; }
    static NemoEngine::Transform ToTransform(const BossMotionTransform& value);
    static NemoEngine::Transform ToLocal(const NemoEngine::Transform& world, const NemoEngine::Transform& parent);

private:
    BossMotion motion_;
    BossBasePose motionStartPose_;
    float motionTimer_ = 0.0f;
};
