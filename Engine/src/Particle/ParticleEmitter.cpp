#include <NemoEngine/Particle/ParticleEmitter.h>
#include <NemoEngine/NemoEngine.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>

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
		if (requestedCount == 0 || particles_.size() >= maxParticles_) {
			return 0;
		}

		const bool isSpawnValid = spawnSettings_.IsValid();
		assert(isSpawnValid && "Particle spawn settings are invalid");
		if (!isSpawnValid) {
			return 0;
		}

		const size_t count = (std::min)(requestedCount, maxParticles_ - particles_.size());
		for (size_t i = 0; i < count; ++i) {
			Transform particleTransform;
			const float angle = Random(0.0f, 2.0f * std::numbers::pi_v<float>);
			const float y = Random(-1.0f, 1.0f);
			const float radial = std::sqrt(1.0f - y * y);
			const Vector3 unit{ radial * std::cos(angle), y, radial * std::sin(angle) };
			Vector3 point{};
			switch (emission.shape) {
			case ParticleShape::Point:
				break;
			case ParticleShape::Box:
				point = { Random(-1.0f, 1.0f), Random(-1.0f, 1.0f), Random(-1.0f, 1.0f) };
				if (emission.isSurfaceOnly) {
					const float xy = emission.halfSize.x * emission.halfSize.y;
					const float xz = emission.halfSize.x * emission.halfSize.z;
					const float yz = emission.halfSize.y * emission.halfSize.z;
					const float face = Random(0.0f, xy + xz + yz);
					const float sign = y < 0.0f ? -1.0f : 1.0f;
					if (face < xy) {
						point.z = sign;
					} else if (face < xy + xz) {
						point.y = sign;
					} else {
						point.x = sign;
					}
				}

				point = point * emission.halfSize;
				break;
			case ParticleShape::Sphere:
				point = unit * (emission.radius * (emission.isSurfaceOnly ? 1.0f : std::cbrt(Random(0.0f, 1.0f))));
				break;
			case ParticleShape::Disk:
			case ParticleShape::Cone: {
				float height = 0.0f;
				float radius = emission.radius;
				if (emission.shape == ParticleShape::Cone) {
					const float t = emission.isSurfaceOnly ? std::sqrt(Random(0.0f, 1.0f)) : std::cbrt(Random(0.0f, 1.0f));
					height = t * emission.height;
					radius *= t;
				}

				if (!emission.isSurfaceOnly) {
					radius *= std::sqrt(Random(0.0f, 1.0f));
				}

				point = { radius * std::cos(angle), height, radius * std::sin(angle) };
				break;
			}
			}

			const Vector3 localOffset = spawnSettings_.localOffset.Sample() + point;
			particleTransform.translate = transform_.translate +
				QuaternionMath::RotateVector(transform_.rotation, transform_.scale * localOffset);
			particleTransform.rotation = transform_.rotation * QuaternionMath::FromEuler(spawnSettings_.rotationEuler.Sample());
			particleTransform.scale = spawnSettings_.startScale.Sample();
			Vector3 velocity = spawnSettings_.velocity.Sample();
			if (emission.direction != ParticleDirection::InitialVelocity) {
				Vector3 direction = emission.axis;
				if (emission.direction == ParticleDirection::Outward && Vector3Math::LengthSq(point) > 0.0f) {
					direction = point;
				}

				direction = Vector3Math::NormalizeWithFallback(direction, { 0, 1, 0 });
				if (emission.direction == ParticleDirection::Spread) {
					const Vector3 reference = std::abs(direction.y) < 0.9f ? Vector3{ 0, 1, 0 } : Vector3{ 1, 0, 0 };
					const Vector3 tangent = Vector3Math::Normalize(Vector3Math::Cross(reference, direction));
					const Vector3 bitangent = Vector3Math::Cross(direction, tangent);
					const float cosine = Random(std::cos(emission.spread), 1.0f);
					const float sine = std::sqrt(1.0f - cosine * cosine);
					direction = direction * cosine + (tangent * std::cos(angle) + bitangent * std::sin(angle)) * sine;
				}

				velocity = QuaternionMath::RotateVector(transform_.rotation, direction) * emission.speed.Sample();
			}

			particles_.emplace_back(particleTransform, velocity,
				spawnSettings_.lifetime.Sample(), spawnSettings_.endScale.Sample(),
				spawnSettings_.startColor.Sample(), spawnSettings_.endColor.Sample(),
				spawnSettings_.angularVelocity.Sample());
		}

		return count;
	}

	void ParticleEmitter::Update(float deltaTime, std::span<const ParticleField> fields) {
		const bool isDeltaTimeValid = std::isfinite(deltaTime) && deltaTime >= 0.0f;
		assert(isDeltaTimeValid && "Particle deltaTime is invalid");
		if (!isDeltaTimeValid) {
			return;
		}

		for (Particle& particle : particles_) {
			particle.Update(deltaTime, motion, transform_.translate);
			if (!particle.IsAlive()) {
				continue;
			}

			//
			for (const ParticleField& field : fields) {
				if (field.ApplyKill(particle)) {
					break;
				}
			}

			if (!particle.IsAlive()) {
				continue;
			}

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

		Vector3 localMin = {
			offset.x.isRandom ? offset.x.min : offset.x.fixed,
			offset.y.isRandom ? offset.y.min : offset.y.fixed,
			offset.z.isRandom ? offset.z.min : offset.z.fixed
		};
		Vector3 localMax = {
			offset.x.isRandom ? offset.x.max : offset.x.fixed,
			offset.y.isRandom ? offset.y.max : offset.y.fixed,
			offset.z.isRandom ? offset.z.max : offset.z.fixed
		};

		const Vector4 color{ 0.2f, 1.0f, 0.2f, 1.0f };
		Transform shapeTransform = transform_;
		shapeTransform.translate += QuaternionMath::RotateVector(transform_.rotation, transform_.scale * ((localMax + localMin) / 2.0f));
		if (emission.direction == ParticleDirection::Fixed || emission.direction == ParticleDirection::Spread) {
			const Vector3 axis = Vector3Math::NormalizeWithFallback(emission.axis, { 0, 1, 0 });
			const Vector3 direction = QuaternionMath::RotateVector(shapeTransform.rotation, axis);
			DrawLine(shapeTransform.translate, shapeTransform.translate + direction, { 1, 0.7f, 0.2f, 1 });
		}

		if (emission.shape == ParticleShape::Disk) {
			DrawWireCircle(shapeTransform, emission.radius, color);
			return;
		}

		if (emission.shape == ParticleShape::Cone) {
			DrawWireCone(shapeTransform, emission.radius, emission.height, color);
			return;
		}

		if (emission.shape == ParticleShape::Sphere) {
			DrawWireSphere(shapeTransform, emission.radius, color);
			return;
		}

		if (emission.shape == ParticleShape::Box) {
			localMin = localMin - emission.halfSize;
			localMax += emission.halfSize;
		}

		if (Vector3Math::LengthSq(localMax - localMin) == 0.0f) {
			for (const Vector3& axis : {Vector3{ 0.1f, 0, 0 }, Vector3{ 0, 0.1f, 0 }, Vector3{ 0, 0, 0.1f }}) {
				DrawLine(shapeTransform.translate - axis, shapeTransform.translate + axis, color);
			}

			return;
		}

		assert(localMin.x <= localMax.x && localMin.y <= localMax.y && localMin.z <= localMax.z);

		Model box = CreatePrimitiveModel(PrimitiveType::Cube);
		box.GetMaterial(0).color = color;
		Transform boxTransform;
		boxTransform.scale = transform_.scale * ((localMax - localMin) / 2.0f);
		boxTransform.rotation = transform_.rotation;
		boxTransform.translate = transform_.translate + QuaternionMath::RotateVector(
			transform_.rotation, transform_.scale * ((localMax + localMin) / 2.0f));
		DrawDebugWire(box, boxTransform);
#endif
	}

} // namespace NemoEngine
