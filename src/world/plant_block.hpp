#pragma once

#include <memory>
#include <vector>

#include "scene/place.hpp"
#include "scene/plant_draw.hpp"
#include "stagekit/plugin/world_scatter.hpp"
#include "world/region_index.hpp"

namespace stageforge {

[[nodiscard]] std::shared_ptr<const PlantBlock> buildPlants(
    RegionId region, const std::vector<stagekit::ScatterPatch>& patches, const OpenPlace& open);
[[nodiscard]] std::uint32_t shownPieces(const PlantPatch& patch, float distance);

}  // namespace stageforge
