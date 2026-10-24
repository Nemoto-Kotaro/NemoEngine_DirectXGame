#pragma once
#include <NemoEngine/NemoEngine.h>
#include "Bullet.h"

	class PlayerBullet :public Bullet {
	public:
		static void RegisterGlobalVariables();
		static void ApplyGlobalVariables();
		void Initialize(const NemoEngine::Vector3& spawnPoint, const NemoEngine::Vector3& velocity)override;
		void Initialize(const NemoEngine::Vector3& spawnPoint, const NemoEngine::Vector3& velocity, int32_t damage, float scale);
		void OnUpdate() override;
		void OnDraw() override;
		void SetDamage(int32_t damage) { damage_ = damage; }
		int32_t GetDamage() const { return damage_; }
	private:

		NemoEngine::Vector3 velocity_;
		int32_t damage_ = 1;

		static inline float lifeTime_ = 3.0f;
		static inline float colliderRadius_ = 0.5f;
	};
