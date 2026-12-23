#include "scene/ground_map.hpp"

#include <algorithm>
#include <cmath>

#include "scene/hit.hpp"

namespace stageforge {
namespace {

using stagekit::Triangle;
using stagekit::Vec3;

constexpr std::size_t kCellsPerSide = 64;
constexpr float kMaxRise = 50;

std::size_t cellIndex(float value, float low, float size) {
    return static_cast<std::size_t>(
        std::clamp((value - low) / size, 0.0F, static_cast<float>(kCellsPerSide - 1)));
}

stagekit::Bounds boundsOf(const Triangle& triangle) {
    stagekit::Bounds out;
    for (const Vec3& corner : triangle.corners) {
        out.add(corner);
    }
    return out;
}

std::optional<float> heightIn(const Triangle& triangle, const Vec3& point) {
    const auto& [a, b, c] = triangle.corners;
    const float whole = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
    const float v = ((point.x - a.x) * (c.z - a.z) - (c.x - a.x) * (point.z - a.z)) / whole;
    const float w = ((b.x - a.x) * (point.z - a.z) - (point.x - a.x) * (b.z - a.z)) / whole;
    const bool inside = v >= -kSeam && w >= -kSeam && v + w <= 1 + kSeam;
    if (!inside) {
        return std::nullopt;
    }
    return a.y + v * (b.y - a.y) + w * (c.y - a.y);
}

}  // namespace

GroundMap::GroundMap(const std::vector<Triangle>& triangles)
    : cells_(kCellsPerSide * kCellsPerSide) {
    std::ranges::copy_if(triangles, std::back_inserter(triangles_), [](const Triangle& triangle) {
        return triangle.normal().y >= stagekit::kMinFloorNormal;
    });
    for (const Triangle& triangle : triangles_) {
        for (const Vec3& corner : triangle.corners) {
            bounds_.add(corner);
        }
    }
    cellSize_ = std::fmax(std::fmax(bounds_.size().x, bounds_.size().z) / kCellsPerSide, 1.0F);
    for (std::size_t index = 0; index < triangles_.size(); ++index) {
        const stagekit::Bounds area = boundsOf(triangles_[index]);
        const std::size_t right = cellIndex(area.high.x, bounds_.low.x, cellSize_);
        const std::size_t bottom = cellIndex(area.high.z, bounds_.low.z, cellSize_);
        for (std::size_t z = cellIndex(area.low.z, bounds_.low.z, cellSize_); z <= bottom; ++z) {
            for (std::size_t x = cellIndex(area.low.x, bounds_.low.x, cellSize_); x <= right; ++x) {
                cells_[z * kCellsPerSide + x].push_back(static_cast<std::uint32_t>(index));
            }
        }
    }
}

std::optional<float> GroundMap::below(const Vec3& point) const {
    if (triangles_.empty()) {
        return std::nullopt;
    }
    const std::size_t cell = cellIndex(point.z, bounds_.low.z, cellSize_) * kCellsPerSide +
                             cellIndex(point.x, bounds_.low.x, cellSize_);
    std::optional<float> best;
    for (const std::uint32_t index : cells_[cell]) {
        const auto height = heightIn(triangles_[index], point);
        if (height && *height <= point.y + kMaxRise && (!best || *height > *best)) {
            best = height;
        }
    }
    return best;
}

}  // namespace stageforge
