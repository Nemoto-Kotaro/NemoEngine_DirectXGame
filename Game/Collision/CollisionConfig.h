#pragma once
#include <cstdint>

enum CollisionLayer : uint32_t {
	CollisionLayer_Player = 0b1,
	CollisionLayer_Enemy = 0b1 << 1,
	CollisionLayer_PlayerBullet = 0b1 << 2,
	CollisionLayer_EnemyBullet = 0b1 << 3,
};