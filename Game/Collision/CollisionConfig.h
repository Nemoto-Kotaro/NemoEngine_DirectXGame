#pragma once
#include <cstdint>

enum CollisionLayer : uint32_t {
	CollisionLayer_Player = 0b1,
	CollisionLayer_Enemy = 0b1 << 1,
};
