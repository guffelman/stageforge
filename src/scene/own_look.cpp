#include "scene/own_look.hpp"

#include <algorithm>
#include <cmath>

namespace stageforge {
namespace {

constexpr float kFullStrength = 0.5F;

float rowPart(const std::array<float, 4>& look) { return std::fmax(look[3] - 1, 0.0F); }

}  // namespace

std::array<float, 4> ownLook(const stagekit::PlacedObject& object) {
    const auto [red, green, blue] = object.ownColor.value_or(stagekit::Tone{});
    const float strength =
        object.ownColor ? std::clamp(object.ownColorStrength, 0.0F, 1.0F) * kFullStrength : 0;
    return {red, green, blue, static_cast<float>(object.paletteRow.value_or(0) + 1) + strength};
}

std::array<float, 4> ownLook(const stagekit::Tone& color) {
    return {color[0], color[1], color[2], 1 + kFullStrength};
}

int paletteRowOf(const std::array<float, 4>& look) { return static_cast<int>(rowPart(look)); }

float strengthOf(const std::array<float, 4>& look) {
    return (rowPart(look) - std::floor(rowPart(look))) / kFullStrength;
}

}  // namespace stageforge
