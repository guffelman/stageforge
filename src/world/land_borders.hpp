#pragma once

#include <vector>

#include "stagekit/utility/math.hpp"
#include "world/world_info.hpp"

namespace stageforge {

using BorderLine = std::vector<stagekit::Vec3>;

[[nodiscard]] std::vector<BorderLine> bordersOnLand(const std::vector<BorderLine>& outlines,
                                                    const WorldInfo& world);

}  // namespace stageforge
