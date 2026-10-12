#include <NemoEngine/Audio/Sound/SoundInstance.h>
#include <cassert>

namespace NemoEngine {

void SoundInstance::Stop() {
	if (!data_ || !data_->sourceVoice) {
		return;
	}

	data_->sourceVoice->Stop();
	data_->sourceVoice->FlushSourceBuffers();
	data_->sourceVoice->DestroyVoice();
	data_->sourceVoice = nullptr;
	data_->isPaused = false;
}

void SoundInstance::Pause() {
	if (!data_ || !data_->sourceVoice || data_->isPaused) {
		return;
	}

	HRESULT hr = data_->sourceVoice->Stop();
	assert(SUCCEEDED(hr));
	data_->isPaused = true;
}

void SoundInstance::Resume() {
	if (!data_ || !data_->sourceVoice || !data_->isPaused) {
		return;
	}

	HRESULT hr = data_->sourceVoice->Start();
	assert(SUCCEEDED(hr));
	data_->isPaused = false;
}

void SoundInstance::SetVolume(float volume) {
	if (!data_ || !data_->sourceVoice) {
		return;
	}

	assert(volume >= 0.0f);
	HRESULT hr = data_->sourceVoice->SetVolume(volume);
	assert(SUCCEEDED(hr));
}

bool SoundInstance::IsPlaying() const {
	if (!data_ || !data_->sourceVoice || data_->isPaused) {
		return false;
	}

	XAUDIO2_VOICE_STATE state{};
	data_->sourceVoice->GetState(&state);
	return state.BuffersQueued > 0;
}

} // namespace NemoEngine
