#include "Random.h"

namespace NemoEngine {

std::mt19937 RandomGenerator::mt_{ std::random_device{}() };


} // namespace NemoEngine
