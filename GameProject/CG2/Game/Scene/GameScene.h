#pragma once

#include <NemoEngine/Scene/BaseScene/BaseScene.h>
#include <NemoEngine/Particle/ParticleEmitter.h>

class GameScene : public NemoEngine::BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

	static constexpr size_t kParticleCount = 10;
	NemoEngine::ParticleEmitter particleEmitter_{ kParticleCount };
	NemoEngine::Vector2 spacing_{ 0.26f, 0.18f };
};
