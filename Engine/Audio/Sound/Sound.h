#pragma once
#include <xaudio2.h>
#include <vector>
namespace NemoEngine {

class SoundManager;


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
