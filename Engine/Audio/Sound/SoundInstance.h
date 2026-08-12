#pragma once
#include <memory>
#include <xaudio2.h>

namespace NemoEngine {

class SoundManager;

// SoundPlay の戻り値。個別の再生を操作するために保持する。
class SoundInstance {
	friend class SoundManager;

public:
	void Stop();
	void Pause();
	void Resume();
	void SetVolume(float volume);
	bool IsPlaying() const;

private:
	struct Data {
		IXAudio2SourceVoice* sourceVoice = nullptr;
		bool isPaused = false;
	};

	explicit SoundInstance(std::shared_ptr<Data> data) : data_(std::move(data)) {}
	std::shared_ptr<Data> data_;
};

} // namespace NemoEngine
