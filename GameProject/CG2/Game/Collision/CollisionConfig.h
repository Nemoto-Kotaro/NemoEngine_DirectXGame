#pragma once
#include <cstdint>

enum CollisionLayer : uint32_t {
	CollisionLayer_Player = 0b1,
	CollisionLayer_PlayerAttack = 0b1 << 1,
	CollisionLayer_BossBody = 0b1 << 2,
	CollisionLayer_BossAttack = 0b1 << 3,
	CollisionLayer_BossShockWave = 0b1 << 4,
	CollisionLayer_PlayerHit = 0b1 << 5,
	CollisionLayer_BossHand = 0b1 << 6,
	CollisionLayer_BossProjectile = 0b1 << 7,
};
