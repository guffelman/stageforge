#include "scene/place_light.hpp"

#include <utility>

namespace stageforge {

PlaceLight lightAt(const stagekit::Weather& weather, const stagekit::WorldLight& world, float hour,
                   std::shared_ptr<const AirTables> air) {
    return {.day = dayLight(weatherAt(weather, hour), world.path, air.get()),
            .exposure = world.exposure,
            .vignette = world.vignette,
            .air = std::move(air)};
}

}  // namespace stageforge
