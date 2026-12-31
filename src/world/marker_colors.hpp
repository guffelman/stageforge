#pragma once

#include <array>
#include <vector>

#include "stagekit/plugin/world_markers.hpp"

namespace stageforge {

[[nodiscard]] std::vector<std::array<float, 3>> colorsOf(
    const std::vector<stagekit::MarkerKind>& kinds);

}  // namespace stageforge
