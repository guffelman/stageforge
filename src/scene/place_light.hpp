#pragma once

#include <vector>

#include "scene/day_light.hpp"

namespace stageforge {

inline constexpr float kShadowReach = 18000;
inline constexpr float kShadowAhead = 0.75F;
inline constexpr float kShadowSight = kShadowReach * (1 + kShadowAhead);

struct PlaceLight {
    DayLight day;
    std::vector<stagekit::PlaceLamp> lamps;
};

}  // namespace stageforge
