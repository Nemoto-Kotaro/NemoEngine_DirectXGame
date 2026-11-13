#pragma once

#include <NemoEngine/Particle/ParticleEffect.h>
#include <NemoEngine/Scene/BaseScene/BaseScene.h>
#include <array>

class ParticlePreviewScene : public NemoEngine::BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

	struct Preview {
		const char* name;
		const char* path;
		NemoEngine::Vector3 position;
		NemoEngine::ParticleEffectPreset preset;
		NemoEngine::ParticleEffect effect;
		bool isLoaded = false;
		bool isContinuous = false;
	};

	void Replay(bool includeContinuous);

	std::array<Preview, 5> previews_{{
		{ "Prism Break", "Resources/ParticleEffects/PrismBreak.json", { -7.0f, 0.0f, 0.0f }, {}, {} },
		{ "Solar Crown", "Resources/ParticleEffects/SolarCrown.json", { -3.5f, 0.0f, 0.0f }, {}, {}, false, true },
		{ "Void Seal", "Resources/ParticleEffects/VoidSeal.json", { 0.0f, 0.0f, 0.0f }, {}, {} },
		{ "Jade Comet", "Resources/ParticleEffects/JadeComet.json", { 3.5f, 0.0f, 0.0f }, {}, {}, false, true },
		{ "Singularity Charge", "Resources/ParticleEffects/SingularityCharge.json", { 7.0f, 0.0f, 0.0f }, {}, {} }
	}};
	float replayTimer_ = 0.0f;
	bool isBloomEnabled_ = true;
};
