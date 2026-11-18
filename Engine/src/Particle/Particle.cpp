#include <NemoEngine/Particle/Particle.h>

#include <NemoEngine/Math/Vector/Vector.h>
#include <algorithm>
#include <cassert>
#include <cmath>

namespace NemoEngine {

	Particle::Particle(const Transform& transform, const Vector3& velocity,
		float lifetime, const Vector3& endScale,
		const Vector4& startColor, const Vector4& endColor, const Vector3& angularVelocity)
		: transform_(transform), velocity_(velocity), angularVelocity_(angularVelocity),
		startScale_(transform.scale), endScale_(endScale),
		startColor_(startColor), endColor_(endColor), color_(startColor), lifetime_(lifetime) {
		isAlive_ = std::isfinite(lifetime) && lifetime > 0.0f;
		assert(isAlive_ && "Particle lifetime is invalid");
	}

	void Particle::Update(float deltaTime, const ParticleMotion& motion, const Vector3& emitterPosition) {
		if (!isAlive_) {
			return;
		}

		deltaTime = (std::min)(deltaTime, lifetime_ - lifetimeTimer_);
		const float previousRemainingTime = lifetime_ - lifetimeTimer_;
		lifetimeTimer_ = (std::min)(lifetimeTimer_ + deltaTime, lifetime_);
		const float t = lifetimeTimer_ / lifetime_;
		const auto sample = [t](const std::vector<Vector2>& keys) {
			if (keys.empty()) {
				return 1.0f;
			}

			if (t < keys.front().x) {
				return keys.front().y;
			}

			for (size_t keyIndex = 1; keyIndex < keys.size(); ++keyIndex) {
				const Vector2& nextKey = keys[keyIndex];
				if (t < nextKey.x) {
					const Vector2& previousKey = keys[keyIndex - 1];
					const float ratio = (t - previousKey.x) / (nextKey.x - previousKey.x);
					return std::lerp(previousKey.y, nextKey.y, ratio);
				}
			}

			return keys.back().y;
		};

		velocity_ += motion.acceleration * deltaTime;
		velocity_ = velocity_ * std::exp(-motion.drag * deltaTime);
		transform_.translate += velocity_ * (sample(motion.speed) * deltaTime);
		if (motion.isConverging && previousRemainingTime > 0.0f) {
			const float remainingRatio = (lifetime_ - lifetimeTimer_) / previousRemainingTime;
			const Vector3 offset = transform_.translate - emitterPosition;
			const Quaternion orbit = QuaternionMath::RotateZ(motion.convergeOrbitSpeed * deltaTime);
			transform_.translate = emitterPosition + QuaternionMath::RotateVector(orbit, offset) * remainingRatio;
		}

		transform_.rotation *= QuaternionMath::FromEuler(angularVelocity_ * deltaTime);
		transform_.scale = Vector3Math::Lerp(startScale_, endScale_, t) * sample(motion.size);

		const Vector3 rgb = ColorMath::LerpHSV({ startColor_.x, startColor_.y, startColor_.z },
			{ endColor_.x, endColor_.y, endColor_.z }, t);
		color_ = { rgb.x, rgb.y, rgb.z, std::lerp(startColor_.w, endColor_.w, t) };
		if (!motion.tint.empty()) {
			Vector3 tint = motion.tint.front().color;
			if (t >= motion.tint.front().time) {
				for (size_t keyIndex = 1; keyIndex < motion.tint.size(); ++keyIndex) {
					const ParticleColorKey& nextKey = motion.tint[keyIndex];
					if (t < nextKey.time) {
						const ParticleColorKey& previousKey = motion.tint[keyIndex - 1];
						const float ratio = (t - previousKey.time) / (nextKey.time - previousKey.time);
						tint = ColorMath::LerpHSV(previousKey.color, nextKey.color, ratio);
						break;
					}

					tint = nextKey.color;
				}
			}




			color_.x *= tint.x;
			color_.y *= tint.y;
			color_.z *= tint.z;
		}




		color_.w *= sample(motion.alpha);

		if (lifetimeTimer_ >= lifetime_) {
			isAlive_ = false;
		}
	}

	void Particle::AddAcceleration(const Vector3& acceleration, float deltaTime) {
		if (isAlive_) {
			velocity_ += acceleration * deltaTime;
		}
	}

} // namespace NemoEngine
