#pragma once
#include <wrl.h>
#include <xaudio2.h>
#include <numbers>
#include <vector>
#include <memory>
#include <string>

#include "Engine/Audio/Sound/Sound.h"

namespace NemoEngine {

class SoundManager {
public:
    void Initialize();
    void Finalize();

    Sound Load(const std::string& filename);
    void Play(const Sound& sound);
    void Update();

private:
    Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;
    IXAudio2MasteringVoice* masterVoice_;
    std::vector<IXAudio2SourceVoice*> voices_;
    std::vector<std::unique_ptr<Sound>> sounds_;
};


} // namespace NemoEngine