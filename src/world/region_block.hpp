#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "scene/place.hpp"
#include "stagekit/plugin/worlds.hpp"
#include "world/region_index.hpp"

namespace stageforge {

struct RegionBlock {
    struct Spot {
        stagekit::Vec3 position;
        float nearest = 0;
        float farthest = 0;
        stagekit::Vec3 middle;
        float radius = 0;
        std::uint32_t model = 0;
    };

    RegionId region = 0;
    bool isRead = true;
    std::vector<stagekit::PlacedObject> objects;
    std::vector<Spot> spots;
    std::vector<stagekit::Matrix> places;
    std::vector<stagekit::PlaceModel> models;
    std::vector<std::string> variations;
    std::unordered_map<std::string_view, std::uint32_t> ids;
    std::unordered_map<std::string_view, std::vector<std::uint32_t>> wholes;
    std::vector<std::string> problems;
    stagekit::Bounds bounds;
    float farthest = 0;
    std::size_t bytes = 0;
};

[[nodiscard]] bool hasSpot(const stagekit::PlacedObject& object);
[[nodiscard]] stagekit::Matrix placeOf(const stagekit::PlacedObject& object, const OpenPlace& open);
[[nodiscard]] std::shared_ptr<const RegionBlock> buildBlock(RegionId region, stagekit::Place place,
                                                            const OpenPlace& open);

}  // namespace stageforge
