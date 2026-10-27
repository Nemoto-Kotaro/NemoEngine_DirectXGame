#pragma once

#include <NemoEngine/Math/Transform/Transform.h>

namespace NemoEngine {

// 描画方法には依存しない、粒子1個の実行時データ。
class Particle {
public:
	Particle(const Transform& transform, const Vector3& velocity,
		float lifetime, const Vector3& endScale,
		const Vector4& startColor, const Vector4& endColor,
		const Vector3& angularVelocity = {});

	// deltaTime は有限かつ 0 以上。ParticleEmitter が呼び出し前に確認する。
	void Update(float deltaTime);
	void AddAcceleration(const Vector3& acceleration, float deltaTime);
	void Kill() { alive_ = false; }

	bool IsAlive() const { return alive_; }
	Transform& GetTransform() { return transform_; }
	const Transform& GetTransform() const { return transform_; }
	const Vector3& GetVelocity() const { return velocity_; }
	const Vector4& GetColor() const { return color_; }
	float GetElapsedTime() const { return elapsedTime_; }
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
	float elapsedTime_ = 0.0f;
	float lifetime_ = 1.0f;
	bool alive_ = true;
};

} // namespace NemoEngine
