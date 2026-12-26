#pragma once

#include <cstdint>
#include <vector>

#include "scene/level.hpp"
#include "stagekit/level/land.hpp"

namespace stageforge {

struct Planting {
    std::vector<level::Paint> grounds;
    float spacing = 500;
    std::size_t most = 0;
    std::uint32_t seed = 1;
};

[[nodiscard]] std::vector<stagekit::Placement> plantSpots(const Scene& scene,
                                                          const Planting& planting);

}  // namespace stageforge
