#pragma once

#include <optional>
#include <string>
#include <vector>

#include "stagekit/plugin/worlds.hpp"
#include "world/area_book.hpp"
#include "world/region_index.hpp"
#include "world/world_water.hpp"

namespace stageforge {

struct WorldInfo {
    RegionIndex regions;
    std::vector<stagekit::WorldSpot> spots;
    AreaBook areas;
    std::vector<stagekit::ModelKind> kinds;
    std::vector<stagekit::LayerInfo> layers;
    std::vector<WorldWater> waters;
    std::optional<WaterColors> waterColors;
    std::optional<OpenSea> openSea;
    std::string looks;
    bool hasMarkers = false;
};

}  // namespace stageforge
