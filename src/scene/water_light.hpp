#pragma once

#include <array>

#include "scene/day_light.hpp"
#include "stagekit/formats/image.hpp"

namespace stageforge {

struct WaterTone {
    std::array<float, 3> color{};
    std::array<float, 3> seen{};
};

[[nodiscard]] float lightPath(float depth, const DayLight& day);
[[nodiscard]] stagekit::Tone under(const WaterTone& water, const stagekit::Tone& floor,
                                   const DayLight& day);

}  // namespace stageforge
