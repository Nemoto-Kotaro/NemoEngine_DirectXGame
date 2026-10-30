#pragma once
#include <NemoEngine/NemoEngine.h>
#include <array>
#include <vector>

class GameSound {
public:
    enum class Id { kTutorialBgm, kBossPre, kBossLoop, kCharge, kShot, kChargeShot, kJump, kSlash, kBossShot, kGan, kRush, kBossMove, kHit, kChargedHit, kDamage, kClearFanfare, kCount };

    static void Initialize();
    static void Update();
    static void Play(Id id, bool loop = false);
    static void Stop(Id id);
    static void StopAll();
    static void StartBgm(Id id);
    static void DebugImGui();

private:
    struct Entry {
        const char* name;
        const char* path;
        float volume = 0.5f;
        const NemoEngine::Sound* sound = nullptr;
        std::vector<NemoEngine::SoundInstance> voices;
    };

    static std::array<Entry, static_cast<size_t>(Id::kCount)> sounds_;
    static inline Id bgm_ = Id::kCount;
};
