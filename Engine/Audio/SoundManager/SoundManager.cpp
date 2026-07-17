#include "SoundManager.h"
#include "Engine/Logger/Logger.h"
#include <cassert>
#include <filesystem>
#include <fstream>


namespace NemoEngine {

void SoundManager::Initialize() {
    Logger::Log("SoundManager::SceneInitialize START\n");
    HRESULT hr = XAudio2Create(&xAudio2_, 0, XAUDIO2_DEFAULT_PROCESSOR);
    assert(SUCCEEDED(hr));
    hr = xAudio2_->CreateMasteringVoice(&masterVoice_);
    assert(SUCCEEDED(hr));
    Logger::Log("SoundManager::SceneInitialize END\n");
}

void SoundManager::Finalize() {
    // 再生中のVoiceを全破棄
    for (auto& voice : voices_) {
        if (voice) {
            voice->Stop();
            voice->DestroyVoice();
        }
    }
    voices_.clear();

    // MasterVoice解放
    if (masterVoice_) {
        masterVoice_->DestroyVoice();
        masterVoice_ = nullptr;
    }

    // XAudio2解放
    xAudio2_.Reset();
}

Sound SoundManager::Load(const std::string& filename) {
    std::ifstream file;
    file.open(filename, std::ios_base::binary);

    assert(file.is_open());

    //RIFFヘッダーの読み込み
    RiffHeader riff;
    file.read((char*)&riff, sizeof(riff));

    //ファイルがRIFFかチェック
    if (strncmp(riff.chunk.id, "RIFF", 4) != 0) {
        assert(0);
    }

    //ファイルがWAVEかチェック
    if (strncmp(riff.type, "WAVE", 4) != 0) {
        assert(0);
    }

    //フォーマットチャンクの読み込み
    FormatChunk format = {};

    //チャンクヘッダーの確認
    file.read((char*)&format, sizeof(ChunkHeader));
    if (strncmp(format.chunk.id, "fmt ", 4) != 0) {
        assert(0);
    }

    //チャンク本体の読み込み
    assert(format.chunk.size <= sizeof(format.fmt));
    file.read((char*)&format.fmt, format.chunk.size);

    //データチャンクの読み込み
    ChunkHeader data;
    file.read((char*)&data, sizeof(data));

    //JUNKチャンクを検出した場合
    if (strncmp(data.id, "JUNK", 4) == 0) {
        //読み取り位置をJUNKファイルの終わりまで進める
        file.seekg(data.size, std::ios_base::cur);
        //再読み込み
        file.read((char*)&data, sizeof(data));
    }

    if (strncmp(data.id, "data_", 4) != 0) {
        assert(0);
    }

    //Dataチャンクのデータ部(波形データ)の読み込み

    Sound sound;
    sound.wfex = format.fmt;
    sound.bufferSize = data.size;
    sound.pBuffer.resize(data.size);

    file.read(reinterpret_cast<char*>(sound.pBuffer.data()), data.size);

    //Waveファイルを閉じる
    file.close();

    return sound;
}

void SoundManager::Play(const Sound& sound) {
    HRESULT result;

    //波状フォーマットをもとにSourceVoiceの生成
    IXAudio2SourceVoice* pSourceVoice = nullptr;
    result = xAudio2_->CreateSourceVoice(&pSourceVoice, &sound.wfex);
    assert(SUCCEEDED(result));

    voices_.push_back(pSourceVoice);

    //再生する波状データの設定
    XAUDIO2_BUFFER buf{};
    buf.pAudioData = sound.pBuffer.data();
    buf.AudioBytes = sound.bufferSize;
    buf.Flags = XAUDIO2_END_OF_STREAM;

    //波状データの再生
    result = pSourceVoice->SubmitSourceBuffer(&buf);
    result = pSourceVoice->Start();
    assert(SUCCEEDED(result));

}

void SoundManager::Update() {
    for (auto it = voices_.begin(); it != voices_.end(); ) {
        XAUDIO2_VOICE_STATE state{};
        (*it)->GetState(&state);

        if (state.BuffersQueued == 0) {
            (*it)->DestroyVoice();
            it = voices_.erase(it);
        } else {
            ++it;
        }
    }

}

} // namespace NemoEngine