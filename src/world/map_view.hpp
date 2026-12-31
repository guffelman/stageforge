#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "assets/model_name.hpp"
#include "scene/place.hpp"
#include "world/map_grid.hpp"
#include "world/world_info.hpp"

namespace stageforge {

struct MapLens {
    stagekit::Bounds shown;
    float distance = 0;
    float pixelsPerMeter = 1;
    float steps = 0;

    [[nodiscard]] bool isClose() const { return pixelsPerMeter > kStockPixels / 2; }
    [[nodiscard]] float modelsFrom(float reach) const { return isClose() ? 0 : reach; }
};

[[nodiscard]] MapLens lensFor(const MapSquare& whole, const MapTile& tile);

struct MapThing {
    ModelName model;
    std::uint64_t id = 0;
    std::uint64_t parent = 0;
    stagekit::Matrix place;
    std::array<float, 4> look{1, 1, 1, 1};
    stagekit::Bounds box;
    float nearest = 0;
    float farthest = 0;

    [[nodiscard]] float width() const { return std::max(box.size().x, box.size().z); }
};

[[nodiscard]] std::uint64_t keyOf(const std::string& id);
[[nodiscard]] stagekit::Bounds boxAround(const stagekit::Vec3& position,
                                         const stagekit::Matrix& place,
                                         const stagekit::Bounds& model);
[[nodiscard]] MapThing thingFrom(const stagekit::PlacedObject& object,
                                 const stagekit::Bounds& model, const OpenPlace& open);
[[nodiscard]] bool isOnMap(const MapThing& thing, const MapLens& lens);

class MapCast {
public:
    [[nodiscard]] stagekit::Bounds add(const stagekit::Place& read, const OpenPlace& open,
                                       const MapLens& lens);
    [[nodiscard]] const std::vector<MapThing>& things() const { return things_; }
    [[nodiscard]] std::optional<float> nearestOf(std::uint64_t id) const;
    void add(std::vector<MapThing> plants);
    template <typename Leaves>
    void drop(const Leaves& leaves) {
        std::erase_if(things_, leaves);
    }

private:
    std::vector<MapThing> things_;
    std::unordered_map<std::uint64_t, float> nearest_;
};

struct MapRound {
    float distance = 0;
    std::vector<RegionId> regions;
};

[[nodiscard]] std::vector<MapRound> roundsFor(const RegionIndex& regions, const MapLens& lens);

}  // namespace stageforge
