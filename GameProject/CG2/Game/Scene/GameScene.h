#pragma once

#include <NemoEngine/Scene/BaseScene/BaseScene.h>
#include <NemoEngine/Assets/Sprite/Sprite.h>
#include <NemoEngine/Particle/ParticleEmitter.h>

class GameScene : public NemoEngine::BaseScene {
private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

	NemoEngine::Sprite sprite_;
	NemoEngine::ParticleEmitter particleEmitter_{ 128 };
	float emitTimer_ = 0.0f;
	int modelChoice_ = 0;
	int textureChoice_ = 1;
};
