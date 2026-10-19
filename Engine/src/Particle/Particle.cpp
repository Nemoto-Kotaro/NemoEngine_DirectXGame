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
		alive_ = std::isfinite(lifetime) && lifetime > 0.0f;
		assert(alive_ && "Particle lifetime is invalid");
	}

	void Particle::Update(float deltaTime) {
		if (!alive_) { return; };
		elapsedTime_ = std::min(elapsedTime_ + deltaTime, lifetime_);
		const float t = elapsedTime_ / lifetime_;

		transform_.translate += velocity_ * deltaTime;
		transform_.rotation *= QuaternionMath::FromEuler(angularVelocity_ * deltaTime);
		transform_.scale = Vector3Math::Lerp(startScale_, endScale_, t);

		color_ = {
			std::lerp(startColor_.x, endColor_.x, t),std::lerp(startColor_.y, endColor_.y, t),
			std::lerp(startColor_.z, endColor_.z, t),std::lerp(startColor_.w, endColor_.w, t)
		};

		if (elapsedTime_ >= lifetime_) alive_ = false;
	}

	void Particle::AddAcceleration(const Vector3& acceleration, float deltaTime) {
		if (alive_) velocity_ += acceleration * deltaTime;
	}

} // namespace NemoEngine
