#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "stagekit/plugin/weather.hpp"
#include "utility/float4.hpp"

namespace stageforge {

struct GridLamp {
    Float4 place{};
    Float4 color{};
    Float4 direction{};
};

struct LampGrid {
    static constexpr std::size_t kSide = 64;
    static constexpr float kCell = 1200;
    static constexpr std::size_t kMostPerCell = 24;

    LampGrid(std::span<const stagekit::PlaceLamp> lamps, const stagekit::Vec3& eye);

    std::vector<GridLamp> lamps;
    std::vector<std::uint32_t> cells;
    std::array<float, 2> corner{};
};

[[nodiscard]] stagekit::PlaceLamp standing(stagekit::PlaceLamp lamp, const stagekit::Matrix& place);

}  // namespace stageforge
