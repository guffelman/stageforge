#include "assets/solid_shape.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kSteps = 65535;
constexpr std::size_t kNearPoints = 65536;

std::uint16_t stepAt(float offset, float grain) {
    return grain > 0
               ? static_cast<std::uint16_t>(std::clamp(std::round(offset / grain), 0.0F, kSteps))
               : std::uint16_t{0};
}

}  // namespace

SolidShape::SolidShape(const stagekit::Bounds& bounds, std::span<const Vec3> points,
                       std::span<const std::uint32_t> corners) {
    if (corners.empty()) {
        return;
    }
    low_ = bounds.low;
    grain_ = bounds.size() * (1 / kSteps);
    points_.reserve(points.size());
    std::ranges::transform(points, std::back_inserter(points_), [&](const Vec3& point) {
        const Vec3 offset = point - low_;
        return Point{stepAt(offset.x, grain_.x), stepAt(offset.y, grain_.y),
                     stepAt(offset.z, grain_.z)};
    });
    if (points.size() > kNearPoints) {
        far_.assign(corners.begin(), corners.end());
        return;
    }
    near_.reserve(corners.size());
    std::ranges::transform(corners, std::back_inserter(near_),
                           [](std::uint32_t corner) { return static_cast<std::uint16_t>(corner); });
}

std::size_t SolidShape::bytes() const {
    return points_.size() * sizeof(Point) + near_.size() * sizeof(std::uint16_t) +
           far_.size() * sizeof(std::uint32_t);
}

std::array<Vec3, 3> SolidShape::operator[](std::size_t triangle) const {
    std::array<Vec3, 3> out;
    for (std::size_t corner = 0; corner < out.size(); ++corner) {
        const std::size_t at = triangle * 3 + corner;
        const auto& [x, y, z] = points_[near_.empty() ? far_[at] : near_[at]];
        out[corner] = {low_.x + static_cast<float>(x) * grain_.x,
                       low_.y + static_cast<float>(y) * grain_.y,
                       low_.z + static_cast<float>(z) * grain_.z};
    }
    return out;
}

}  // namespace stageforge
