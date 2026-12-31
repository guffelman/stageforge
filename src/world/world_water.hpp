#pragma once

#include <array>
#include <vector>

#include "stagekit/plugin/world_water.hpp"

namespace stageforge {

using stagekit::WaterColors;
using stagekit::WaterTriangle;
using stagekit::WorldWater;

struct OpenSea {
    std::array<float, 3> color{0, 0, 0};
    std::array<float, 3> clearDepth{0, 0, 0};
    float reach = 0;
    std::vector<float> fromLand;
};

}  // namespace stageforge
