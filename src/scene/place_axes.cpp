#include "scene/place_axes.hpp"

#include <cmath>
#include <format>
#include <utility>

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr double kTenth = 10;

double rounded(float value, double steps) {
    return std::round(static_cast<double>(value) * steps) / steps + 0.0;
}

}  // namespace

PlaceAxes::PlaceAxes(Three axes) : axes_(std::move(axes)) {}

char PlaceAxes::line(std::size_t axis) const {
    const Vec3& along = axes_.at(axis).along;
    const float x = std::fabs(along.x);
    const float y = std::fabs(along.y);
    const float z = std::fabs(along.z);
    if (y >= x && y >= z) {
        return 'y';
    }
    return x >= z ? 'x' : 'z';
}

Vec3 PlaceAxes::written(const Vec3& position) const {
    return {stagekit::dot(position, axes_[0].along), stagekit::dot(position, axes_[1].along),
            stagekit::dot(position, axes_[2].along)};
}

Vec3 PlaceAxes::read(const Vec3& numbers) const {
    return axes_[0].along * numbers.x + axes_[1].along * numbers.y + axes_[2].along * numbers.z;
}

std::string PlaceAxes::text(const Vec3& position) const {
    const Vec3 numbers = written(position);
    return std::format("{}, {}, {}", rounded(numbers.x, kTenth), rounded(numbers.y, kTenth),
                       rounded(numbers.z, kTenth));
}

std::string PlaceAxes::groundText(const Vec3& position) const {
    const Vec3 numbers = written(position);
    const std::array<float, 3> values{numbers.x, numbers.y, numbers.z};
    std::string out;
    for (std::size_t axis = 0; axis < values.size(); ++axis) {
        if (line(axis) != 'y') {
            out += std::format("{}{}", out.empty() ? "" : ", ", rounded(values[axis], 1));
        }
    }
    return out;
}

}  // namespace stageforge
