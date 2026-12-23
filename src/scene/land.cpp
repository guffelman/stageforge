#include "scene/land.hpp"

#include <algorithm>
#include <cmath>

#include "scene/hit.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

int nearestIndex(float along) {
    const float index = std::round((along + Land::kHalfSize) / Land::kSpacing);
    return static_cast<int>(std::clamp(index, 0.0F, static_cast<float>(Land::kCells)));
}

}  // namespace

Paint readPaint(std::string_view name) {
    const auto found = std::ranges::find(kPaintNames, name);
    if (found == kPaintNames.end()) {
        stagekit::fail("there is no paint called {}", name);
    }
    return static_cast<Paint>(found - kPaintNames.begin());
}

const LandPoint& Land::nearest(float x, float z) const {
    return at(nearestIndex(x), nearestIndex(z));
}

Vec3 Land::position(int column, int row) const {
    return {static_cast<float>(column) * kSpacing - kHalfSize, at(column, row).height,
            static_cast<float>(row) * kSpacing - kHalfSize};
}

std::optional<float> Land::height(float x, float z) const {
    const float across = (x + kHalfSize) / kSpacing;
    const float down = (z + kHalfSize) / kSpacing;
    if (across < 0 || down < 0 || across > kCells || down > kCells) {
        return std::nullopt;
    }
    const int column = std::min(static_cast<int>(across), kCells - 1);
    const int row = std::min(static_cast<int>(down), kCells - 1);
    const float u = across - static_cast<float>(column);
    const float v = down - static_cast<float>(row);
    const float start = at(column, row).height;
    const float end = at(column + 1, row + 1).height;
    if (u > v) {
        const float corner = at(column + 1, row).height;
        return start + (corner - start) * u + (end - corner) * v;
    }
    const float corner = at(column, row + 1).height;
    return start + (corner - start) * v + (end - corner) * u;
}

std::optional<float> Land::hit(const Ray& ray) const {
    Nearest<bool> nearest;
    for (int cell = 0; cell < kCells * kCells; ++cell) {
        const int column = cell % kCells;
        const int row = cell / kCells;
        const Vec3 start = position(column, row);
        const Vec3 end = position(column + 1, row + 1);
        nearest.offer(hitTriangle(ray, {start, position(column, row + 1), end}), true);
        nearest.offer(hitTriangle(ray, {start, end, position(column + 1, row)}), true);
    }
    return nearest.value ? std::optional(nearest.distance) : std::nullopt;
}

}  // namespace stageforge
