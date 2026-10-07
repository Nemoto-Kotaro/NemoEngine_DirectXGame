#pragma once

#include <cstdint>

namespace NemoEngine {

struct PSOHandle {
    uint32_t index = UINT32_MAX;

    bool IsValid() const { return index != UINT32_MAX; }
    bool operator==(const PSOHandle&) const = default;
};

} // namespace NemoEngine
