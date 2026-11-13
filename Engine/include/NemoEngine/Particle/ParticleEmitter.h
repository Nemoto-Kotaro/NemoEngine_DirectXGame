#pragma once

#include <NemoEngine/Particle/Particle.h>
#include <NemoEngine/Particle/ParticleField.h>
#include <NemoEngine/Particle/ParticleSpawnSettings.h>
#include <NemoEngine/Assets/Model/Model.h>

#include <cstddef>
#include <span>
#include <vector>

namespace NemoEngine {

	enum class ParticleShape { Point, Box, Sphere, Disk, Cone };
	enum class ParticleDirection { InitialVelocity, Fixed, Outward, Spread };

	struct ParticleEmission {
		ParticleShape shape = ParticleShape::Point;
		bool isSurfaceOnly = false;
		Vector3 halfSize{ 0.5f, 0.5f, 0.5f };
		float radius = 0.5f;
		float height = 1.0f;
		ParticleDirection direction = ParticleDirection::InitialVelocity;
		Vector3 axis{ 0, 1, 0 };
		float spread = 0.4f;
		FloatParameter speed = FloatParameter::Fixed(1.0f);
	};

	//パーティクル生成器
	class ParticleEmitter {
	public:
		explicit ParticleEmitter(size_t maxParticles = 256);

		ParticleEmission emission;
		ParticleMotion motion;
		BlendMode blendMode = BlendMode::kAdd;

		const Model& GetModel() const { return model_; }
		Transform& GetTransform() { return transform_; }
		const Transform& GetTransform() const { return transform_; }
		ParticleSpawnSettings& GetSpawnSettings() { return spawnSettings_; }
		const ParticleSpawnSettings& GetSpawnSettings() const { return spawnSettings_; }
		std::vector<Particle>& GetParticles() { return particles_; }
		const std::vector<Particle>& GetParticles() const { return particles_; }

		void SetIsBillboard(bool isBillboard) { isBillboard_ = isBillboard; }
		bool  IsBillboard() const { return isBillboard_; }

		size_t GetMaxParticles() const { return maxParticles_; }
		void SetMaxParticles(size_t count); //生成量の最大

		void SetModel(Model& model);
		void SetTexture(size_t id, Texture texture);
		void SetTextureForAllSubMeshes(Texture texture);

		size_t Emit(size_t requestedCount); //生成した数をリターン
		void Update(float deltaTime, std::span<const ParticleField> fields = {});
		void DrawDebug() const;
		void Clear() { particles_.clear(); }

	private:
		Transform transform_{};
		ParticleSpawnSettings spawnSettings_{};
		std::vector<Particle> particles_;
		size_t maxParticles_;
		Model model_;
		bool isBillboard_ = true;

	};

} // namespace NemoEngine
