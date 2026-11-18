#pragma once

#include <NemoEngine/Particle/ParticleEmitter.h>
#include <filesystem>
#include <string>

namespace NemoEngine {

struct ParticleEmitterPreset {
	std::string name = "Emitter";
	std::string modelPath;
	std::string texturePath;
	Vector3 offset{};
	Vector3 rotation{};
	ParticleSpawnSettings spawn;
	ParticleEmission emission;
	ParticleMotion motion;
	bool isBillboard = true;
	bool isAdditive = true;
	int count = 10;
	int capacity = 256;
	float delay = 0.0f;
	bool isRepeating = false;
	float interval = 0.1f;
	float duration = 1.0f;
};

struct ParticleEffectPreset {
	std::vector<ParticleEmitterPreset> emitters{ ParticleEmitterPreset{} };
	std::vector<ParticleField> fields;
	bool isBillboard = false;

	bool IsValid() const;
	bool Load(const std::filesystem::path& path);
	bool Save(const std::filesystem::path& path) const;
	bool operator==(const ParticleEffectPreset& other) const;
};

class ParticleEffect {
public:
	bool Play(const ParticleEffectPreset& preset, const Vector3& position, int onlyEmitterIndex = -1);
	void Update(float deltaTime);
	void Draw();
	void Stop();
	bool IsFinished() const;
	size_t GetParticleCount() const;

private:
	struct Track {
		ParticleEmitter emitter;
		double delay = 0.0;
		double interval = 0.0;
		double duration = 0.0;
		size_t emittedBatches = 0;
		int count = 0;
	};
	std::vector<Track> tracks_;
	std::vector<ParticleField> fields_;
	Vector3 position_{};
	bool isBillboard_ = false;
	double effectTimer_ = 0.0;
};

#ifdef USE_IMGUI
class ParticleEffectEditor {
public:
	void Open(bool shouldFocus = true);
	bool IsOpen() const { return isOpen_; }
	void Update(float deltaTime);
	void Draw();

private:
	ParticleEffectPreset preset_;
	ParticleEffectPreset savedPreset_;
	ParticleEffect preview_;
	std::string path_;
	std::string savedPath_;
	std::vector<std::filesystem::path> presetFiles_;
	std::string pendingLoadPath_;
	void RefreshPresetFiles();
	std::string message_;
	int emitterIndex_ = 0;
	int curveIndex_ = 0;
	int fieldIndex_ = 0;
	float timelineDragStart_ = 0.0f;
	float timelineDragScale_ = 0.0f;
	bool isBoundsVisible_ = true;
	bool isOpen_ = false;
	bool hasPreset_ = false;
	bool isDeselectPending_ = false;
};
#endif

} // namespace NemoEngine
