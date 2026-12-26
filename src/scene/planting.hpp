#pragma once

#include <cstdint>
#include <vector>

#include "scene/land.hpp"
#include "scene/scene.hpp"

namespace stageforge {

struct Planting {
    std::vector<Paint> grounds;
    float spacing = 500;
    std::size_t most = 0;
    std::uint32_t seed = 1;
};

[[nodiscard]] std::vector<stagekit::Placement> plantSpots(const Scene& scene,
                                                          const Planting& planting);

}  // namespace stageforge
