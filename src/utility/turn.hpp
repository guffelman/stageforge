#pragma once

#include <array>
#include <cmath>

namespace stageforge {

[[nodiscard]] inline std::array<float, 4> normalized(const std::array<float, 4>& turn) {
    const auto& [x, y, z, w] = turn;
    const float size = std::sqrt(x * x + y * y + z * z + w * w);
    return size > 0 ? std::array{x / size, y / size, z / size, w / size}
                    : std::array{0.0F, 0.0F, 0.0F, 1.0F};
}

}  // namespace stageforge
