#pragma once
#include <random>

namespace NemoEngine {

class RandomGenerator {
public:
    static void SetSeed(uint32_t seed) {
        mt_.seed(seed);
    }

    static float Range(float min, float max) {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(mt_);
    }

private:
    static std::mt19937 mt_;
};

} // namespace NemoEngine
