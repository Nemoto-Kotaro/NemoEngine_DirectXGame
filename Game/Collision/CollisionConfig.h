#pragma once
#include <cstdint>

enum CollisionLayer : uint32_t {
	CollisionLayer_Player = 0b1,
	CollisionLayer_PlayerAttack = 0b1 << 1,
	CollisionLayer_BossBody = 0b1 << 2,
};
