#include "HitParticles.h"
#include <NemoEngine/NemoEngine.h>

using namespace NemoEngine;

void HitParticles::Initialize(const Vector4& color) {
    particles_.Clear();
    Model model = CreatePrimitiveModel(PrimitiveType::Cube);
    auto& material = model.GetMaterial(0);
    material.enableLighting = false;
    material.alphaMode = AlphaMode::kBlend;
    material.blendMode = BlendMode::kAdd;
    particles_.SetModel(model);
    particles_.SetIsBillboard(false);
    auto& spawn = particles_.GetSpawnSettings();
    spawn.startColor = Vector4Parameter::Fixed(color);
    spawn.endColor = Vector4Parameter::Fixed({color.x, color.y, color.z, 0.0f});
    spawn.endScale = Vector3Parameter::Fixed({});
    spawn.lifetime = FloatParameter::Range(0.25f, 0.45f);
    spawn.rotationEuler = Vector3Parameter::Range({-3.0f, -3.0f, -3.0f}, {3.0f, 3.0f, 3.0f});
    spawn.angularVelocity = Vector3Parameter::Range({-8.0f, -8.0f, -8.0f}, {8.0f, 8.0f, 8.0f});
}

void HitParticles::Emit(const Vector3& position, float strength) {
    particles_.GetTransform().translate = position;
    auto& spawn = particles_.GetSpawnSettings();
    const float speed = 4.0f * strength;
    spawn.localOffset = Vector3Parameter::Range(Vector3{-0.08f, -0.08f, -0.08f} * strength, Vector3{0.08f, 0.08f, 0.08f} * strength);
    spawn.velocity = Vector3Parameter::Range({-speed, -speed, -speed * 0.4f}, {speed, speed, speed * 0.4f});
    spawn.startScale = Vector3Parameter::Range(Vector3{0.035f, 0.035f, 0.035f} * strength, Vector3{0.075f, 0.075f, 0.075f} * strength);
    particles_.Emit(static_cast<size_t>(16.0f * strength));
}

void HitParticles::Update() {
    particles_.Update(GetDeltaTime());
}

void HitParticles::Draw() {
    DrawParticleEmitter(particles_);
}
