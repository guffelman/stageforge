#include "world/water_grid.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

namespace stageforge {
namespace {

constexpr float kHalf = 0.5F;

int firstWithin(float at, int size) {
    return static_cast<int>(std::ceil(std::clamp(at - kHalf, 0.0F, static_cast<float>(size))));
}

stagekit::Bounds boxOf(const std::vector<WaterTriangle>& surface) {
    stagekit::Bounds out;
    for (const WaterTriangle& triangle : surface) {
        for (const auto& [x, z] : triangle.points) {
            out.add({x, 0, z});
        }
    }
    return out;
}

}  // namespace

void eachRow(const WaterGrid& grid, const WaterTriangle& triangle, const WaterRow& put) {
    std::array<std::array<float, 2>, 3> corners{};
    float top = std::numeric_limits<float>::max();
    float bottom = std::numeric_limits<float>::lowest();
    for (std::size_t at = 0; at < corners.size(); ++at) {
        const auto& [x, z] = triangle.points[at];
        corners[at] = {(x - grid.x) / grid.stepX, (z - grid.z) / grid.stepZ};
        top = std::fmin(top, corners[at][1]);
        bottom = std::fmax(bottom, corners[at][1]);
    }
    for (int y = firstWithin(top, grid.height); y < firstWithin(bottom, grid.height); ++y) {
        const float row = static_cast<float>(y) + kHalf;
        float left = std::numeric_limits<float>::max();
        float right = std::numeric_limits<float>::lowest();
        for (std::size_t at = 0; at < corners.size(); ++at) {
            const auto& [ax, ay] = corners[at];
            const auto& [bx, by] = corners[(at + 1) % corners.size()];
            if ((ay <= row) != (by <= row)) {
                const float x = ax + (row - ay) / (by - ay) * (bx - ax);
                left = std::fmin(left, x);
                right = std::fmax(right, x);
            }
        }
        put(y, firstWithin(left, grid.width), firstWithin(right, grid.width));
    }
}

void eachRowAround(const WaterGrid& grid, const WorldWater& water, const WaterRow& put) {
    const stagekit::Bounds box = boxOf(water.surface);
    if (box.empty()) {
        for (int y = 0; y < grid.height; ++y) {
            put(y, 0, grid.width);
        }
        return;
    }
    const int left = firstWithin((box.low.x - grid.x) / grid.stepX, grid.width);
    const int right = firstWithin((box.high.x - grid.x) / grid.stepX, grid.width);
    const int top = firstWithin((box.low.z - grid.z) / grid.stepZ, grid.height);
    const int bottom = firstWithin((box.high.z - grid.z) / grid.stepZ, grid.height);
    for (int y = 0; y < grid.height; ++y) {
        if (y < top || y >= bottom) {
            put(y, 0, grid.width);
        } else {
            put(y, 0, left);
            put(y, right, grid.width);
        }
    }
}

}  // namespace stageforge
