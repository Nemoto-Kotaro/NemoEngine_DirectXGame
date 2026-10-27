#pragma once

#include <NemoEngine/Particle/Particle.h>
#include <NemoEngine/Particle/ParticleField.h>
#include <NemoEngine/Particle/ParticleSpawnSettings.h>
#include <NemoEngine/Assets/Model/Model.h>

#include <cstddef>
#include <span>
#include <vector>

namespace NemoEngine {

	//パーティクル生成器
	class ParticleEmitter {
	public:
		explicit ParticleEmitter(size_t maxParticles = 256);

		const Model& GetModel() const { return model_; }
		Transform& GetTransform() { return transform_; }
		const Transform& GetTransform() const { return transform_; }
		ParticleSpawnSettings& GetSpawnSettings() { return spawnSettings_; }
		const ParticleSpawnSettings& GetSpawnSettings() const { return spawnSettings_; }
		std::vector<Particle>& GetParticles() { return particles_; }
		const std::vector<Particle>& GetParticles() const { return particles_; }

		void SetIsBillboard(bool isBillboard) { billboard_ = isBillboard; }
		bool  IsBillboard() const { return billboard_; }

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
		bool billboard_ = true;

	};

} // namespace NemoEngine
