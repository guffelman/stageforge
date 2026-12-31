#pragma once

#include <array>

#include "stagekit/plugin/worlds.hpp"

namespace stageforge {

[[nodiscard]] std::array<float, 4> ownLook(const stagekit::PlacedObject& object);
[[nodiscard]] std::array<float, 4> ownLook(const stagekit::Tone& color);
[[nodiscard]] int paletteRowOf(const std::array<float, 4>& look);
[[nodiscard]] float strengthOf(const std::array<float, 4>& look);

}  // namespace stageforge
