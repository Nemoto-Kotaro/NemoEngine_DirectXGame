#pragma once
#include <NemoEngine/NemoEngine.h>
#include "Bullet.h"

	class PlayerBullet :public Bullet {
	public:
		static void RegisterGlobalVariables();
		static void ApplyGlobalVariables();
		static void DebugImGui();
		void SetCamera(NemoEngine::Camera* camera) { camera_ = camera; }
		void Initialize(const NemoEngine::Vector3& spawnPoint, const NemoEngine::Vector3& velocity)override;
		void Initialize(const NemoEngine::Vector3& spawnPoint, const NemoEngine::Vector3& velocity, int32_t damage, float scale, bool isCharged);
		void Launch(const NemoEngine::Vector3& velocity, int32_t damage, bool isCharged);
		void OnUpdate() override;
		void OnDraw() override;
		void OnCollision(const NemoEngine::CollisionInfo& info) override;
		void SetDamage(int32_t damage) { damage_ = damage; }

		int32_t GetDamage() const { return damage_; }

	private:

		NemoEngine::Vector3 velocity_;
		int32_t damage_ = 1;
		bool isCharged_ = false;
		NemoEngine::Camera* camera_ = nullptr;
		NemoEngine::Model glowModel_;

		static inline float lifeTime_ = 3.0f;
		static inline float colliderRadius_ = 0.5f;
		static inline NemoEngine::Vector3 energyColor_{0.04f, 0.65f, 1.0f};
		static inline float intensity_ = 1.0f;
		static inline float flowSpeed_ = 3.0f;
		static inline float rimPower_ = 2.5f;
		static inline float glowScale_ = 1.16f;
	};
