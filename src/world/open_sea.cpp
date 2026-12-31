#include "world/open_sea.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

#include "world/water_grid.hpp"

namespace stageforge {
namespace {

constexpr float kReachShare = 0.125F;

std::vector<float> landDistances(const WaterGrid& grid, const WorldWater& sea) {
    const auto wide = static_cast<std::size_t>(grid.width);
    std::vector<float> out(wide * static_cast<std::size_t>(grid.height), 0);
    const auto flood = [&](int y, int left, int right) {
        const auto row = out.begin() + static_cast<std::ptrdiff_t>(y) * grid.width;
        std::fill(row + left, row + std::max(left, right), std::numeric_limits<float>::infinity());
    };
    for (const WaterTriangle& triangle : sea.surface) {
        eachRow(grid, triangle, flood);
    }
    eachRowAround(grid, sea, flood);

    const float slant = std::hypot(grid.stepX, grid.stepZ);
    const auto sweep = [&](int y, int x, int back) {
        float& now = out[static_cast<std::size_t>(y) * wide + static_cast<std::size_t>(x)];
        const auto from = [&](int column, int row, float step) {
            if (column >= 0 && column < grid.width && row >= 0 && row < grid.height) {
                now = std::fmin(
                    now,
                    out[static_cast<std::size_t>(row) * wide + static_cast<std::size_t>(column)] +
                        step);
            }
        };
        from(x + back, y, grid.stepX);
        from(x - 1, y + back, slant);
        from(x, y + back, grid.stepZ);
        from(x + 1, y + back, slant);
    };
    for (int y = 0; y < grid.height; ++y) {
        for (int x = 0; x < grid.width; ++x) {
            sweep(y, x, -1);
        }
    }
    for (int y = grid.height - 1; y >= 0; --y) {
        for (int x = grid.width - 1; x >= 0; --x) {
            sweep(y, x, 1);
        }
    }
    return out;
}

float median(std::vector<float>& values) {
    const auto middle = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
    std::ranges::nth_element(values, middle);
    return *middle;
}

}  // namespace

const WorldWater* endlessWater(const WorldInfo& world) {
    const WorldWater* best = nullptr;
    for (const WorldWater& water : world.waters) {
        if (water.isEndless && (best == nullptr || water.height > best->height)) {
            best = &water;
        }
    }
    return best;
}

std::optional<OpenSea> openSeaOf(const WorldInfo& world) {
    const WorldWater* sea = endlessWater(world);
    if (sea == nullptr || !world.waterColors) {
        return std::nullopt;
    }
    const WaterColors& map = *world.waterColors;
    const stagekit::Vec3 size = map.area.size();
    const WaterGrid grid{map.area.low.x,
                         map.area.low.z,
                         size.x / static_cast<float>(map.width),
                         size.z / static_cast<float>(map.height),
                         map.width,
                         map.height};
    const float reach = std::fmin(size.x, size.z) * kReachShare;
    std::vector<float> distances = landDistances(grid, *sea);
    std::vector<std::size_t> open;
    for (std::size_t cell = 0; cell < distances.size(); ++cell) {
        if (distances[cell] >= reach) {
            open.push_back(cell);
        }
    }
    if (open.empty()) {
        return std::nullopt;
    }
    OpenSea out;
    out.reach = reach;
    std::vector<float> values(open.size());
    const auto middleOf = [&](const std::vector<std::array<float, 3>>& cells, std::size_t channel) {
        std::ranges::transform(open, values.begin(),
                               [&](std::size_t cell) { return cells[cell][channel]; });
        return median(values);
    };
    for (std::size_t channel = 0; channel < out.color.size(); ++channel) {
        out.color[channel] = middleOf(map.color, channel);
        out.clearDepth[channel] = middleOf(map.clearDepth, channel);
    }
    for (float& distance : distances) {
        distance = std::fmin(distance, reach);
    }
    out.fromLand = std::move(distances);
    return out;
}

}  // namespace stageforge
