#pragma once

#include <cmath>

namespace stageforge {

struct MapBox {
    float west = 0;
    float north = 0;
    float east = 0;
    float south = 0;
    bool operator==(const MapBox&) const = default;

    [[nodiscard]] float side() const { return std::fmax(east - west, south - north); }
};

}  // namespace stageforge
