#pragma once
#include <NemoEngine/NemoEngine.h>
#include "Bullet.h"

	class PlayerBullet :public Bullet {
	public:
		void Initialize(const NemoEngine::Vector3& spawnPoint, const NemoEngine::Vector3& velocity)override;
		void OnUpdate() override;
		void OnDraw() override;
	private:

		NemoEngine::Vector3 velocity_;
		float radius_;

		static inline float lifeTime_ = 3.0f;
		static inline float colliderRadius_ = 0.5f;
	};
