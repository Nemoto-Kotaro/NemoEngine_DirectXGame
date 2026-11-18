#include <NemoEngine/Particle/ParticleField.h>
#include <NemoEngine/Particle/Particle.h>
#include <NemoEngine/NemoEngine.h>

#include <cmath>
#include <numbers>

namespace NemoEngine {

bool ParticleField::Contains(const Vector3& position) const {
	if (!std::isfinite(radius) || radius < 0.0f) {
		return false;
	}

	return Vector3Math::LengthSq(position - center) <= radius * radius;
}

bool ParticleField::ApplyKill(Particle& particle) const {
	if (!isKillEnabled || !particle.IsAlive() || !Contains(particle.GetTransform().translate)) {
		return false;
	}

	particle.Kill();
	return true;
}

void ParticleField::ApplyWind(Particle& particle, float deltaTime) const {
	if (isWindEnabled && particle.IsAlive() && Contains(particle.GetTransform().translate)) {
		particle.AddAcceleration(windAcceleration, deltaTime);
	}
}

void ParticleField::DrawDebug() const {
#ifdef NEMO_DEV_TOOLS
	if (!std::isfinite(radius) || radius <= 0.0f) {
		return;
	}

	constexpr int kSegments = 32;
	Vector4 color;

	if (isKillEnabled) {
		color = { 1.0f, 0.2f, 0.2f, 1.0f };
	} else if (isWindEnabled) {
		color = { 0.2f, 0.8f, 1.0f, 1.0f };
	} else {
		color = { 0.6f, 0.6f, 0.6f, 1.0f };
	}

	for (int axis = 0; axis < 3; ++axis) {
		for (int i = 0; i < kSegments; ++i) {
			const float a = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i) / kSegments;
			const float b = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i + 1) / kSegments;
			const auto point = [&](float angle) {
				const float u = std::cos(angle) * radius;
				const float v = std::sin(angle) * radius;
				switch (axis) {
				case 0: return center + Vector3{ 0.0f, u, v }; // YZ
				case 1: return center + Vector3{ u, 0.0f, v }; // XZ
				default: return center + Vector3{ u, v, 0.0f }; // XY
				}
			};

			DrawLine(point(a), point(b), color);
		}
	}
#endif
}

} // namespace NemoEngine
