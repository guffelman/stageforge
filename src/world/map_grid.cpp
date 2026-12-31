#include "world/map_grid.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace stageforge {
namespace {

constexpr float kTrimmed = 0.001F;
constexpr float kMargin = 0.04F;
constexpr float kLeastSquare = 200;
constexpr float kAnyHeight = 1e6F;

std::pair<float, float> spread(std::vector<float> values) {
    const auto at = [&](float share) {
        const auto place = values.begin() + static_cast<std::ptrdiff_t>(
                                                share * static_cast<float>(values.size() - 1));
        std::ranges::nth_element(values, place);
        return *place;
    };
    const float low = at(kTrimmed);
    return {low, at(1 - kTrimmed)};
}

}  // namespace

MapSquare squareOf(const RegionIndex& regions) {
    std::vector<float> across;
    std::vector<float> along;
    for (RegionId id = 0; id < regions.size(); ++id) {
        if (const stagekit::WorldRegion& region = regions.at(id); region.objects > 0) {
            const stagekit::Vec3 middle = region.seenFrom.center();
            across.push_back(middle.x);
            along.push_back(middle.z);
        }
    }
    if (across.empty()) {
        return {-kLeastSquare / 2, -kLeastSquare / 2, kLeastSquare};
    }
    const auto [west, east] = spread(std::move(across));
    const auto [north, south] = spread(std::move(along));
    const float size = std::max({east - west, south - north, kLeastSquare}) * (1 + 2 * kMargin);
    return {(west + east - size) / 2, (north + south - size) / 2, size};
}

MapSquare squareOf(const MapSquare& whole, const MapTile& tile) {
    const float size = whole.size / static_cast<float>(1U << tile.level);
    return {whole.x + static_cast<float>(tile.x) * size,
            whole.z + static_cast<float>(tile.y) * size, size};
}

stagekit::Bounds columnOver(const MapSquare& square) {
    return {{square.x, -kAnyHeight, square.z},
            {square.x + square.size, kAnyHeight, square.z + square.size}};
}

bool meetsOnMap(const stagekit::Bounds& a, const stagekit::Bounds& b) {
    return a.low.x <= b.high.x && a.high.x >= b.low.x && a.low.z <= b.high.z && a.high.z >= b.low.z;
}

}  // namespace stageforge
