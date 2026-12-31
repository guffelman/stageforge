#pragma once

#include <cstdint>
#include <unordered_set>
#include <vector>

#include "world/map_view.hpp"
#include "world/world_catalogue.hpp"

namespace stageforge {

struct MapEdit {
    std::uint64_t key = 0;
    std::uint64_t stock = 0;
    std::vector<MapThing> before;
    std::vector<MapThing> after;
};

struct TileEdits {
    std::uint64_t key = 0;
    std::unordered_set<std::uint64_t> gone;
    std::vector<MapThing> added;
};

[[nodiscard]] std::vector<MapEdit> mapEditsFrom(
    const stagekit::PlaceEdits& edits, const std::vector<stagekit::PlacedObject>& originals,
    const AssetIndex& models, const OpenPlace& open);
[[nodiscard]] TileEdits editsOn(const std::vector<MapEdit>& edits, const MapLens& lens);

}  // namespace stageforge
