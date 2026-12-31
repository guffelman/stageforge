#pragma once

#include <functional>

#include "world/world_water.hpp"

namespace stageforge {

struct WaterGrid {
    float x = 0;
    float z = 0;
    float stepX = 1;
    float stepZ = 1;
    int width = 0;
    int height = 0;
};

using WaterRow = std::function<void(int y, int left, int right)>;

void eachRow(const WaterGrid& grid, const WaterTriangle& triangle, const WaterRow& put);
void eachRowAround(const WaterGrid& grid, const WorldWater& water, const WaterRow& put);

}  // namespace stageforge
