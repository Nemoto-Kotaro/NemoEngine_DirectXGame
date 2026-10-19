#include "SoundManager.h"
#include <NemoEngine/Core/Logger/Logger.h>
#include <NemoEngine/Core/Utility/StringUtility/StringUtility.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <cassert>
#include <utility>

namespace NemoEngine {

void SoundManager::Initialize() {
    Logger::Log("SoundManager::SceneInitialize START\n");

    HRESULT hr = MFStartup(MF_VERSION);
    assert(SUCCEEDED(hr));
    mediaFoundationStarted_ = true;

    hr = XAudio2Create(&xAudio2_, 0, XAUDIO2_DEFAULT_PROCESSOR);
    assert(SUCCEEDED(hr));
    hr = xAudio2_->CreateMasteringVoice(&masterVoice_);
    assert(SUCCEEDED(hr));
    Logger::Log("SoundManager::SceneInitialize END\n");
}

void SoundManager::Finalize() {
    for (auto& voice : voices_) {
        if (voice->sourceVoice) {
            voice->sourceVoice->Stop();
            voice->sourceVoice->DestroyVoice();
            voice->sourceVoice = nullptr;
        }
    }
    voices_.clear();
    soundCache_.clear();

    if (masterVoice_) {
        masterVoice_->DestroyVoice();
        masterVoice_ = nullptr;
    }
    xAudio2_.Reset();

    if (mediaFoundationStarted_) {
        MFShutdown();
        mediaFoundationStarted_ = false;
    }
}

const Sound& SoundManager::Load(const std::string& filename) {
    if (const auto found = soundCache_.find(filename); found != soundCache_.end()) {
        return found->second;
    }

    Microsoft::WRL::ComPtr<IMFSourceReader> reader;
    const std::wstring wideFilename = ConvertString(filename);
    HRESULT hr = MFCreateSourceReaderFromURL(wideFilename.c_str(), nullptr, &reader);
    assert(SUCCEEDED(hr));

    // XAudio2へ渡せるPCM形式で読み出す。
    Microsoft::WRL::ComPtr<IMFMediaType> requestedType;
    hr = MFCreateMediaType(&requestedType);
    assert(SUCCEEDED(hr));
    hr = requestedType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    assert(SUCCEEDED(hr));
    hr = requestedType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
    assert(SUCCEEDED(hr));
    hr = reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, requestedType.Get());
    assert(SUCCEEDED(hr));

    Microsoft::WRL::ComPtr<IMFMediaType> currentType;
    hr = reader->GetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, &currentType);
    assert(SUCCEEDED(hr));

    WAVEFORMATEX* waveFormat = nullptr;
    UINT32 waveFormatSize = 0;
    hr = MFCreateWaveFormatExFromMFMediaType(currentType.Get(), &waveFormat, &waveFormatSize, MFWaveFormatExConvertFlag_Normal);
    assert(SUCCEEDED(hr));

    Sound sound;
    sound.wfex = *waveFormat;
    CoTaskMemFree(waveFormat);

    while (true) {
        DWORD streamIndex = 0;
        DWORD flags = 0;
        LONGLONG timestamp = 0;
        Microsoft::WRL::ComPtr<IMFSample> sample;
        hr = reader->ReadSample(
            MF_SOURCE_READER_FIRST_AUDIO_STREAM,
            0,
            &streamIndex,
            &flags,
            &timestamp,
            &sample);
        assert(SUCCEEDED(hr));

        if (sample) {
            Microsoft::WRL::ComPtr<IMFMediaBuffer> buffer;
            hr = sample->ConvertToContiguousBuffer(&buffer);
            assert(SUCCEEDED(hr));

            BYTE* audioData = nullptr;
            DWORD maxLength = 0;
            DWORD currentLength = 0;
            hr = buffer->Lock(&audioData, &maxLength, &currentLength);
            assert(SUCCEEDED(hr));
            sound.pBuffer.insert(sound.pBuffer.end(), audioData, audioData + currentLength);
            buffer->Unlock();
        }

        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
            break;
        }
    }

    sound.bufferSize = static_cast<unsigned int>(sound.pBuffer.size());
    return soundCache_.emplace(filename, std::move(sound)).first->second;
}

SoundInstance SoundManager::Play(const Sound& sound, float volume, bool loop) {
    IXAudio2SourceVoice* sourceVoice = nullptr;
    HRESULT hr = xAudio2_->CreateSourceVoice(&sourceVoice, &sound.wfex);
    assert(SUCCEEDED(hr));

    XAUDIO2_BUFFER buffer{};
    buffer.pAudioData = sound.pBuffer.data();
    buffer.AudioBytes = sound.bufferSize;
    buffer.Flags = XAUDIO2_END_OF_STREAM;
	buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;

    hr = sourceVoice->SubmitSourceBuffer(&buffer);
    assert(SUCCEEDED(hr));
	hr = sourceVoice->SetVolume(volume);
	assert(SUCCEEDED(hr));
    hr = sourceVoice->Start();
    assert(SUCCEEDED(hr));

	auto voice = std::make_shared<SoundInstance::Data>();
	voice->sourceVoice = sourceVoice;
	voices_.push_back(voice);
	return SoundInstance(voice);
}

void SoundManager::Update() {
    for (auto it = voices_.begin(); it != voices_.end();) {
		if (!(*it)->sourceVoice) {
			it = voices_.erase(it);
			continue;
		}

        XAUDIO2_VOICE_STATE state{};
		(*it)->sourceVoice->GetState(&state);
        if (state.BuffersQueued == 0) {
			(*it)->sourceVoice->DestroyVoice();
			(*it)->sourceVoice = nullptr;
            it = voices_.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace NemoEngine
