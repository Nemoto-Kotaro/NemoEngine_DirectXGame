#include "Particle.h"
#include <algorithm>

using namespace NemoEngine;

// ============================================================
// 基本処理
// ============================================================

void Particle::Initialize(const std::string& texturePath) {
	sprite_.texture_ = TextureLoad(texturePath);
	sprite_.material_.psoName = "Transparent";
	sprite_.material_.enableLighting = false;
}

void Particle::Update() {
	const float deltaTime = GetDeltaTime();
	for (ParticleData& particle : particles_) {
		particle.velocity += particle.acceleration * deltaTime;
		particle.position += particle.velocity * deltaTime;
		particle.scale += particle.scaleVelocity * deltaTime;
		particle.elapsedTime += deltaTime;
	}

	particles_.erase(
		std::remove_if(particles_.begin(), particles_.end(),
			[](const ParticleData& particle) { return particle.elapsedTime >= particle.lifeTime; }),
		particles_.end());
}

void Particle::Draw(const Camera& camera) {
	const Quaternion cameraRotation = camera.GetTransform().rotation;
	for (const ParticleData& particle : particles_) {
		const float lifeRatio = particle.elapsedTime / particle.lifeTime;
		const float alpha = particle.color.w * (1.0f - lifeRatio);

		sprite_.material_.color = { particle.color.x, particle.color.y, particle.color.z, alpha };
		const Matrix4x4 world = MakeAffineMatrix(
			{ particle.scale, particle.scale, particle.scale }, cameraRotation, particle.position);
		DrawSprite(sprite_, world, RenderDimension::Render3D);
	}

}

void Particle::DrawScreenSpace(const Camera& camera, float pixelsPerUnit) {
	for (const ParticleData& particle : particles_) {
		const float lifeRatio = particle.elapsedTime / particle.lifeTime;
		const float alpha = particle.color.w * (1.0f - lifeRatio);
		const float screenScale = particle.scale * pixelsPerUnit;
		const Vector2 screenPosition = camera.WorldToScreen(particle.position);

		sprite_.material_.color = { particle.color.x, particle.color.y, particle.color.z, alpha };
		const Transform2D transform = {
			.scale{screenScale, screenScale},
			.rotation{0.0f},
			.position{screenPosition.x, screenPosition.y},
		};
		DrawSprite(sprite_, transform);
	}

}

void Particle::Emit(const ParticleData& particle) {
	particles_.push_back(particle);
}

void Particle::Clear() {
	particles_.clear();
}
