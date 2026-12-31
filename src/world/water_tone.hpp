#pragma once

#include "scene/water_light.hpp"
#include "world/world_info.hpp"

namespace stageforge {

[[nodiscard]] WaterTone toneAt(const WorldInfo& world, const WorldWater& water, float x, float z,
                               float path);
[[nodiscard]] WaterTone toneAt(const WorldInfo& world, float x, float z, float path);

}  // namespace stageforge
