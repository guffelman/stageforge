#pragma once

#include <optional>

#include "world/world_info.hpp"

namespace stageforge {

[[nodiscard]] const WorldWater* endlessWater(const WorldInfo& world);
[[nodiscard]] std::optional<OpenSea> openSeaOf(const WorldInfo& world);

}  // namespace stageforge
