#include "scene/water_light.hpp"

#include <algorithm>
#include <cmath>

namespace stageforge {
namespace {

using stagekit::Tone;

constexpr float kGamma = 2.2F;
constexpr float kLowestLight = 0.0001F;

}  // namespace

float lightPath(float depth, const DayLight& day) {
    return depth + depth / std::fmax(day.toLight.y, kLowestLight);
}

Tone under(const WaterTone& water, const Tone& floor, const DayLight& day) {
    const Tone light = lightOn({0, 1, 0}, day);
    Tone out{};
    for (std::size_t channel = 0; channel < out.size(); ++channel) {
        const float deep = std::pow(std::clamp(water.color[channel], 0.0F, 1.0F), kGamma);
        out[channel] = std::lerp(deep * light[channel], floor[channel], water.seen[channel]);
    }
    return out;
}

}  // namespace stageforge
