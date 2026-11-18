#include <NemoEngine/Particle/ParticleEffect.h>
#include <NemoEngine/NemoEngine.h>
#include <cassert>
#include <cmath>
#include <fstream>

namespace NemoEngine {
	float Random(float min, float max) { return (min + max) / 2.0f; }
	Texture TextureLoad(const std::string&) { return {}; }
	Model ModelLoad(const std::string&) { return {}; }
	Model CreatePrimitiveModel(PrimitiveType) { return {}; }
	void DrawParticleEmitter(ParticleEmitter&) {}
	void DrawParticleEmitter(ParticleEmitter&, const Vector3&) {}
	void DrawModel(Model&, const Transform&) {}
	void DrawLine(const Vector3&, const Vector3&, const Vector4&) {}
	VertexLayout MeshHandle::GetVertexLayout() const { return VertexLayout::PositionUVNormal; }
}

int main(int argc, char** argv) {
	using namespace NemoEngine;
	const Vector3 redAcrossHue = ColorMath::LerpHSV(ColorMath::HSVToRGB({ 0.95f, 1, 1 }),
		ColorMath::HSVToRGB({ 0.05f, 1, 1 }), 0.5f);
	assert(redAcrossHue.x > 0.99f && redAcrossHue.y < 0.01f && redAcrossHue.z < 0.01f);
	assert(argc >= 2);
	const std::filesystem::path path = argv[1];
	for (int index = 2; index < argc; ++index) {
		ParticleEffectPreset galleryPreset;
		assert(galleryPreset.Load(argv[index]));
	}

	ParticleEffectPreset preset;
	preset.isBillboard = true;
	preset.emitters.emplace_back();
	auto& emitter = preset.emitters.back();
	emitter.name = "Sparks";
	emitter.isRepeating = true;
	emitter.delay = 0.25f;
	emitter.emission.shape = ParticleShape::Cone;
	emitter.motion.alpha = { {0, 1}, {0.5f, 0.25f}, {1, 0} };
	preset.fields.emplace_back();
	preset.fields.back().isWindEnabled = true;
	assert(preset.Save(path));
	emitter.count = 20;
	assert(preset.Save(path));
	ParticleEffectPreset loaded;
	assert(loaded.Load(path));
	assert(loaded == preset);
	assert(loaded.emitters.size() == 2 && loaded.fields.front().isWindEnabled);
	assert(loaded.emitters.back().count == 20 && loaded.emitters.back().delay == 0.25f);
	assert(loaded.emitters.back().emission.shape == ParticleShape::Cone);
	assert(loaded.emitters.back().motion.alpha[1].y == 0.25f);
	std::ofstream(path) << "{}";
	assert(!loaded.Load(path) && loaded.emitters.size() == 2);
	emitter.motion.alpha[1].x = 0.0f;
	assert(!(loaded == preset));
	assert(!preset.Save(path));

	Transform transform;
	transform.scale = { 1, 1, 1 };
	Particle particle(transform, { 2, 0, 0 }, 2.0f, transform.scale, { 1, 1, 1, 1 }, { 1, 1, 1, 1 });
	ParticleMotion motion;
	motion.acceleration = { 2, 0, 0 };
	motion.drag = std::log(2.0f);
	motion.size = { {0, 1}, {1, 3} };
	motion.alpha = { {0, 1}, {1, 0} };
	particle.Update(1.0f, motion);
	assert(std::abs(particle.GetTransform().translate.x - 2.0f) < 0.001f);
	assert(particle.GetTransform().scale.x == 2.0f && particle.GetColor().w == 0.5f);

	ParticleEmitter testEmitter(2);
	testEmitter.emission.shape = ParticleShape::Cone;
	testEmitter.emission.isSurfaceOnly = true;
	assert(testEmitter.Emit(3) == 2);
	assert(testEmitter.GetParticles()[0].GetTransform().translate.y > 0.0f);
	assert(testEmitter.Emit(1) == 0);

	transform.translate = { 2, 0, 0 };
	Particle orbitingParticle(transform, {}, 2.0f, transform.scale, { 1, 1, 1, 1 }, { 1, 1, 1, 1 });
	ParticleMotion convergence;
	convergence.isConverging = true;
	convergence.convergeOrbitSpeed = 1.5707963f;
	const Vector3 center{ 1, 0, 0 };
	orbitingParticle.Update(1.0f, convergence, center);
	const Vector3 halfway = orbitingParticle.GetTransform().translate;
	assert(std::abs(halfway.x - 1.0f) < 0.001f && std::abs(halfway.y - 0.5f) < 0.001f);
	orbitingParticle.Update(1.0f, convergence, center);
	assert(Vector3Math::DistanceSq(orbitingParticle.GetTransform().translate, center) < 0.000001f);
}
