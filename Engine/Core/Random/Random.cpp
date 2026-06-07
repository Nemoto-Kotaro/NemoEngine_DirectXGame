#include "Random.h"

std::mt19937 Random::mt_{ std::random_device{}() };
