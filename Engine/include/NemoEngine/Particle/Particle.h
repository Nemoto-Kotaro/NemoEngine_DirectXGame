#pragma once

#include <NemoEngine/Math/Transform/Transform.h>
#include <vector>

namespace NemoEngine {

	struct ParticleColorKey {
		float time = 0.0f;
		Vector3 color{ 1, 1, 1 };
	};

	struct ParticleMotion {
		Vector3 acceleration{};
		float drag = 0.0f;
		float convergeOrbitSpeed = 0.0f;
		bool isConverging = false;
		bool isFacingCenter = false;
		std::vector<Vector2> size, alpha, speed;
		std::vector<ParticleColorKey> tint;
	};

// 描画方法には依存しない、粒子1個の実行時データ。
class Particle {
public:
	Particle(const Transform& transform, const Vector3& velocity,
		float lifetime, const Vector3& endScale,
		const Vector4& startColor, const Vector4& endColor,
		const Vector3& angularVelocity = {});

	// deltaTime は有限かつ 0 以上。ParticleEmitter が呼び出し前に確認する。
	void Update(float deltaTime, const ParticleMotion& motion, const Vector3& emitterPosition = {});
	void AddAcceleration(const Vector3& acceleration, float deltaTime);
	void Kill() { isAlive_ = false; }

	bool IsAlive() const { return isAlive_; }
	Transform& GetTransform() { return transform_; }
	const Transform& GetTransform() const { return transform_; }
	const Vector3& GetVelocity() const { return velocity_; }
	const Vector4& GetColor() const { return color_; }
	float GetElapsedTime() const { return lifetimeTimer_; }
	float GetLifetime() const { return lifetime_; }

private:
	Transform transform_;
	Vector3 velocity_;
	Vector3 angularVelocity_;
	Vector3 startScale_;
	Vector3 endScale_;
	Vector4 startColor_;
	Vector4 endColor_;
	Vector4 color_;
	float lifetimeTimer_ = 0.0f;
	float lifetime_ = 1.0f;
	bool isAlive_ = true;
};

} // namespace NemoEngine
