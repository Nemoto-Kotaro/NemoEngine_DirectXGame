#pragma once
#include <wrl.h>
#include <xaudio2.h>
#include <numbers>
#include <vector>
namespace NemoEngine {

class SoundManager;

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


class Sound {
	friend class SoundManager;
private:
	//波状フォーマット
	WAVEFORMATEX wfex;
	//バッファの先頭アドレス
	std::vector<BYTE> pBuffer;
	//バッファサイズ
	unsigned int bufferSize = 0;
};


} // namespace NemoEngine