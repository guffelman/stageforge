#pragma once

#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

#include "assets/model_name.hpp"
#include "scene/place.hpp"
#include "stagekit/plugin/worlds.hpp"
#include "world/keep_order.hpp"
#include "world/map_view.hpp"
#include "world/model_pool.hpp"
#include "world/region_extents.hpp"

namespace stageforge {

[[nodiscard]] stagekit::Matrix placeOf(const stagekit::ScatterPatch& patch,
                                       const stagekit::Scattered& piece, const OpenPlace& open);

class MapPlants {
public:
    explicit MapPlants(std::size_t limit) : limit_(limit) {}

    [[nodiscard]] std::optional<stagekit::Bounds> extentOf(RegionId region) const {
        return extents_.of(region);
    }
    [[nodiscard]] std::vector<MapThing> read(const stagekit::IWorlds& worlds, RegionId region,
                                             const OpenPlace& open, ModelPool& models,
                                             const MapLens& lens);

private:
    using Patches = std::shared_ptr<const std::vector<stagekit::ScatterPatch>>;

    [[nodiscard]] Patches patchesOf(const stagekit::IWorlds& worlds, RegionId region,
                                    const OpenPlace& open);
    [[nodiscard]] stagekit::Bounds sizeOf(const stagekit::IWorlds& worlds, const ModelStep& step,
                                          ModelPool& models);

    std::size_t limit_;
    RegionExtents extents_;
    std::mutex mutex_;
    std::unordered_map<ModelStep, stagekit::Bounds, ModelStepHash> sizes_;
    std::unordered_map<RegionId, Patches> kept_;
    KeepOrder<RegionId> order_;
};

}  // namespace stageforge
