#pragma once

#include <NemoEngine/Particle/ParticleEffect.h>
#include <NemoEngine/Scene/BaseScene/BaseScene.h>

class ClickParticleScene : public NemoEngine::BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void PostUpdate() override;
	void Draw() override;

	float particleDepth_ = 10.0f;
	std::string presetPath_ = "Resources/ParticleEffects/PrismBreak.json";
	std::vector<NemoEngine::ParticleEffect> effects_;
};
