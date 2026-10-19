#include <NemoEngine/Particle/ParticleEmitter.h>
#include <NemoEngine/NemoEngine.h>

#include <algorithm>
#include <cassert>
#include <cmath>

namespace NemoEngine {
	ParticleEmitter::ParticleEmitter(size_t maxParticles) : maxParticles_(maxParticles) {
		particles_.reserve(maxParticles);
	}

	void ParticleEmitter::SetMaxParticles(size_t count) {
		maxParticles_ = count;
	}


	void ParticleEmitter::SetModel(Model& model) {
		model_ = model;
	}

	void ParticleEmitter::SetTexture(size_t id, Texture texture) {
		model_.SetTexture(id,texture);
	}

	void ParticleEmitter::SetTextureForAllSubMeshes(Texture texture) {
		model_.SetTextureForAllSubMeshes(texture);
	}

	size_t ParticleEmitter::Emit(size_t requestedCount) {
		if (requestedCount == 0 || particles_.size() >= maxParticles_) return 0;
		const bool valid = spawnSettings_.IsValid();
		assert(valid && "Particle spawn settings are invalid");
		if (!valid) return 0;
		const size_t count = (std::min)(requestedCount, maxParticles_ - particles_.size());
		for (size_t i = 0; i < count; ++i) {
			Transform particleTransform;
			const Vector3 localOffset = spawnSettings_.localOffset.Sample();
			particleTransform.translate = transform_.translate +
				QuaternionMath::RotateVector(transform_.rotation, transform_.scale * localOffset);
			particleTransform.rotation = transform_.rotation * QuaternionMath::FromEuler(spawnSettings_.rotationEuler.Sample());
			particleTransform.scale = spawnSettings_.startScale.Sample();
			particles_.emplace_back(particleTransform, spawnSettings_.velocity.Sample(),
				spawnSettings_.lifetime.Sample(), spawnSettings_.endScale.Sample(),
				spawnSettings_.startColor.Sample(), spawnSettings_.endColor.Sample(),
				spawnSettings_.angularVelocity.Sample());
		}

		return count;
	}

	void ParticleEmitter::Update(float deltaTime, std::span<const ParticleField> fields) {
		const bool valid = std::isfinite(deltaTime) && deltaTime >= 0.0f;
		assert(valid && "Particle deltaTime is invalid");
		if (!valid) return;
		for (Particle& particle : particles_) {
			particle.Update(deltaTime);
			if (!particle.IsAlive()) continue;

			//
			for (const ParticleField& field : fields) {
				if (field.ApplyKill(particle)) break;
			}

			if (!particle.IsAlive()) continue;
			for (const ParticleField& field : fields) {
				field.ApplyWind(particle, deltaTime);
			}
		}

		particles_.erase(
			std::remove_if(particles_.begin(), particles_.end(),
				[](const Particle& particle) {return !particle.IsAlive();	}),
			particles_.end());
	}

	void ParticleEmitter::DrawDebug() const {
#ifdef NEMO_DEV_TOOLS
		const Vector3Parameter& offset = spawnSettings_.localOffset;
		if (!offset.IsValid()) {
			return;
		}

		const Vector3 localMin = {
			offset.x.random ? offset.x.min : offset.x.fixed,
			offset.y.random ? offset.y.min : offset.y.fixed,
			offset.z.random ? offset.z.min : offset.z.fixed
		};
		const Vector3 localMax = {
			offset.x.random ? offset.x.max : offset.x.fixed,
			offset.y.random ? offset.y.max : offset.y.fixed,
			offset.z.random ? offset.z.max : offset.z.fixed
		};

		assert(localMin.x <= localMax.x && localMin.y <= localMax.y && localMin.z <= localMax.z);

		Model box = CreatePrimitiveModel(PrimitiveType::Cube);
		box.GetMaterial(0).color = { 0.2f, 1.0f, 0.2f, 1.0f };
		Transform boxTransform;
		boxTransform.scale = transform_.scale * ((localMax - localMin) / 2.0f);
		boxTransform.rotation = transform_.rotation;
		boxTransform.translate = transform_.translate + QuaternionMath::RotateVector(
			transform_.rotation, transform_.scale * ((localMax + localMin) / 2.0f));
		DrawDebugWire(box, boxTransform);
#endif
	}

} // namespace NemoEngine
