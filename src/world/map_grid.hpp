#pragma once

#include <compare>

#include "world/region_index.hpp"

namespace stageforge {

inline constexpr int kTilePixels = 512;
inline constexpr float kStockPixels = 3.5F;

struct MapSquare {
    float x = 0;
    float z = 0;
    float size = 0;
};

struct MapTile {
    unsigned level = 0;
    unsigned x = 0;
    unsigned y = 0;

    [[nodiscard]] MapTile up(unsigned back = 1) const {
        return {level - back, x >> back, y >> back};
    }
    [[nodiscard]] MapTile down(unsigned quarter) const {
        return {level + 1, x * 2 + quarter % 2, y * 2 + quarter / 2};
    }
    auto operator<=>(const MapTile&) const = default;
};

[[nodiscard]] MapSquare squareOf(const RegionIndex& regions);
[[nodiscard]] MapSquare squareOf(const MapSquare& whole, const MapTile& tile);
[[nodiscard]] stagekit::Bounds columnOver(const MapSquare& square);
[[nodiscard]] bool meetsOnMap(const stagekit::Bounds& a, const stagekit::Bounds& b);

}  // namespace stageforge
