#pragma once
#include <wrl.h>
#include <xaudio2.h>
#include <numbers>
#include <vector>

//チャンクヘッダ
struct ChunkHeader {
	char id[4];
	int32_t size;
};

//RIFFヘッダチャンク
struct RiffHeader {
	ChunkHeader chunk;
	char type[4];
};

//FMTチャンク
struct FormatChunk {
	ChunkHeader chunk;
	WAVEFORMATEX fmt;
};

//音声データ
struct SoundData {
	//波状フォーマット
	WAVEFORMATEX wfex;
	//バッファの先頭アドレス
	BYTE* pBuffer;
	//バッファサイズ
	unsigned int bufferSize;
};

class SoundPlayer {
public:
	SoundPlayer(const char* filename);

	//音声再生
	void SoundPlayWave();


	static void Initialize();
	static void Finalize();


private:

	static Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;
	static IXAudio2MasteringVoice* masterVoice_;
	static std::vector<SoundData*> instances_;
	SoundData* soundData_ = nullptr;
	//サウンドの読み込み
	void SoundLoadWave(const char* filename);
	//サウンドの解放
	static void SoundUnload(SoundData* soundData);

};