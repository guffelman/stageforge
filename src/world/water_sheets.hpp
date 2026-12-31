#pragma once

#include <array>
#include <vector>

#include "stagekit/utility/math.hpp"
#include "world/world_info.hpp"

namespace stageforge {

struct WaterSheet {
    std::size_t first = 0;
    std::size_t count = 0;
    float height = 0;
    stagekit::Vec3 middle;
    float radius = 0;
};

struct WaterSheets {
    std::vector<std::array<float, 3>> corners;
    std::vector<WaterSheet> sheets;
};

[[nodiscard]] WaterSheets sheetsOf(const std::vector<WorldWater>& waters);

}  // namespace stageforge
