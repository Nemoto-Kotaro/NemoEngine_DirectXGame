#pragma once

#include <NemoEngine/Scene/BaseScene/BaseScene.h>
#include <NemoEngine/Assets/Sprite/Sprite.h>
#include <NemoEngine/Particle/ParticleEmitter.h>
#include <NemoEngine/Graphics/Effects/Beam.h>
#include <array>

class GameScene : public NemoEngine::BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;
	void SelectModel(size_t index);
	void SelectParticleModel();
	void DrawDemoUI();

	std::array<NemoEngine::Model, 6> modelSources_;
	std::array<NemoEngine::Model, 2> models_;
	std::array<NemoEngine::Transform, 2> modelTransforms_;
	std::array<NemoEngine::Vector3, 2> modelRotations_{};
	std::array<int, 2> modelChoices_{ 1, 0 };
	std::array<int, 2> modelTextureChoices_{};
	std::array<bool, 2> modelVisible_{ true, true };
	std::array<NemoEngine::Texture, 3> textures_;
	NemoEngine::Sprite sprite_;
	bool spriteVisible_ = true;
	int spriteTextureChoice_ = 1;
	bool cropEnabled_ = false;
	NemoEngine::ParticleEmitter particleEmitter_{ 512 };
	std::array<NemoEngine::ParticleField, 2> fields_;
	NemoEngine::Vector3 emitterRotation_{};
	NemoEngine::Vector4 startColor_{ 1.0f, 0.8f, 0.2f, 1.0f };
	NemoEngine::Vector4 endColor_{ 1.0f, 0.2f, 0.1f, 0.0f };
	bool particlesVisible_ = true;
	bool autoEmit_ = true;
	bool simulate_ = true;
	bool showBounds_ = true;
	float emitInterval_ = 0.1f;
	int emitCount_ = 8;
	float emitTimer_ = 0.0f;
	int particleModelChoice_ = 0;
	int particleTextureChoice_ = 1;
	NemoEngine::Beam beam_;
	bool beamVisible_ = true;
};
