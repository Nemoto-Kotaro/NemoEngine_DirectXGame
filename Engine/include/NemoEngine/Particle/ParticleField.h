#pragma once

#include <NemoEngine/Math/Vector/Vector.h>

namespace NemoEngine {

class Particle;

 //パーティクルに影響を与える場
struct ParticleField {
	Vector3 center{};
	float radius = 1.0f;
	bool isKillEnabled = false;
	bool isWindEnabled = false;
	Vector3 windAcceleration{};

	bool Contains(const Vector3& position) const;
	bool ApplyKill(Particle& particle) const;
	void ApplyWind(Particle& particle, float deltaTime) const;

	//開発用描画
	void DrawDebug() const;
};

} // namespace NemoEngine
