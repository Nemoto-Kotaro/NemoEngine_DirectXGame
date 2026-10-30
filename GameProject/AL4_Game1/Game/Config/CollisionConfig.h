#pragma once
#include <cstdint>

enum CollisionLayer : uint32_t {
	CollisionLayer_Player = 0b1,
	CollisionLayer_PlayerAttack = 0b1 << 1,
	CollisionLayer_Enemy = 0b1 << 2,
	CollisionLayer_EnemyAttack = 0b1 << 3,
	CollisionLayer_Stage = 0b1 << 4,
	CollisionLayer_PlayerBullet = 0b1 << 5,
};
