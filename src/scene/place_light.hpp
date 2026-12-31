#pragma once

#include <memory>
#include <optional>
#include <vector>

#include "scene/air_tables.hpp"
#include "scene/day_light.hpp"

namespace stageforge {

inline constexpr float kShadowAhead = 0.75F;
[[nodiscard]] constexpr float shadowSight(float reach) { return reach * (1 + kShadowAhead); }

struct PlaceLight {
    DayLight day;
    std::vector<stagekit::PlaceLamp> lamps;
    std::optional<stagekit::Exposure> exposure;
    float vignette = 0;
    std::shared_ptr<const AirTables> air;

    [[nodiscard]] bool needsFinish() const { return exposure || vignette > 0 || day.bloom > 0; }
};

[[nodiscard]] PlaceLight lightAt(const stagekit::Weather& weather,
                                 const stagekit::WorldLight& world, float hour,
                                 std::shared_ptr<const AirTables> air = nullptr);

}  // namespace stageforge
