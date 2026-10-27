#pragma once
#include <NemoEngine/Particle/ParticleEmitter.h>

class HitParticles {
public:
    void Initialize(const NemoEngine::Vector4& color);
    void Emit(const NemoEngine::Vector3& position, float strength = 1.0f);
    void Update();
    void Draw();

private:
    NemoEngine::ParticleEmitter particles_{256};
};
