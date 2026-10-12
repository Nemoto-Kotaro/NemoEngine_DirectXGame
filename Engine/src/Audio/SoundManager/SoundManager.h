#pragma once
#include <wrl.h>
#include <xaudio2.h>
#include <numbers>
#include <vector>
#include <memory>
#include <string>

#include <NemoEngine/Audio/Sound/Sound.h>
#include <NemoEngine/Audio/Sound/SoundInstance.h>

namespace NemoEngine {

class SoundManager {
public:
    void Initialize();
    void Finalize();

    Sound Load(const std::string& filename);
    SoundInstance Play(const Sound& sound, float volume = 1.0f, bool loop = false);
    void Update();

private:
    Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;
    IXAudio2MasteringVoice* masterVoice_;
    std::vector<std::shared_ptr<SoundInstance::Data>> voices_;
    std::vector<std::unique_ptr<Sound>> sounds_;
    bool mediaFoundationStarted_ = false;
};


} // namespace NemoEngine
