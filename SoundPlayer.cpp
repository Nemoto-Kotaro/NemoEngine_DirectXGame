#include "SoundPlayer.h"
#include <string>
#include <filesystem>
#include <fstream>
#include <cassert>

#pragma comment(lib,"xaudio2.lib")

Microsoft::WRL::ComPtr<IXAudio2> SoundPlayer::xAudio2_ = nullptr;
IXAudio2MasteringVoice* SoundPlayer::masterVoice_ = nullptr;
std::vector<SoundData*> SoundPlayer::instances_;

SoundPlayer::SoundPlayer(const char* filename) {
    SoundLoadWave(filename);
    instances_.push_back(soundData_);
}

void SoundPlayer::Initialize() {
    HRESULT hr = XAudio2Create(&xAudio2_, 0, XAUDIO2_DEFAULT_PROCESSOR);
    assert(SUCCEEDED(hr));
    hr = xAudio2_->CreateMasteringVoice(&masterVoice_);
    assert(SUCCEEDED(hr));
}

void SoundPlayer::Finalize() {
    xAudio2_.Reset();

    //Resetがされてから音声データをすべて解放する
    for (SoundData* sound : instances_) {
        SoundUnload(sound);
        delete sound;
    }

    instances_.clear();
}

//サウンドの読み込み
void SoundPlayer::SoundLoadWave(const char* filename) {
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

    if (strncmp(data.id, "data", 4) != 0) {
        assert(0);
    }

    //Dataチャンクのデータ部(波形データ)の読み込み
    char* pBuffer = new char[data.size];
    file.read(pBuffer, data.size);

    //Waveファイルを閉じる
    file.close();

    soundData_ = new SoundData;
    soundData_->wfex = format.fmt;
    soundData_->pBuffer = reinterpret_cast<BYTE*>(pBuffer);
    soundData_->bufferSize = data.size;
}

//サウンドの解放
void SoundPlayer::SoundUnload(SoundData* soundData) {
    delete[] soundData->pBuffer;

    soundData->pBuffer = 0;
    soundData->bufferSize = 0;
    soundData->wfex = {};
}

void SoundPlayer::SoundPlayWave() {
    HRESULT result;

    //波状フォーマットをもとにSourceVoiceの生成
    IXAudio2SourceVoice* pSourceVoice = nullptr;
    result = xAudio2_->CreateSourceVoice(&pSourceVoice, &soundData_->wfex);
    assert(SUCCEEDED(result));

    //再生する波状データの設定
    XAUDIO2_BUFFER buf{};
    buf.pAudioData = soundData_->pBuffer;
    buf.AudioBytes = soundData_->bufferSize;
    buf.Flags = XAUDIO2_END_OF_STREAM;

    //波状データの再生
    result = pSourceVoice->SubmitSourceBuffer(&buf);
    result = pSourceVoice->Start();
    assert(SUCCEEDED(result));
}