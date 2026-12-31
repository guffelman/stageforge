#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "stagekit/utility/math.hpp"

namespace stageforge {

class SolidShape {
public:
    SolidShape() = default;
    SolidShape(const stagekit::Bounds& bounds, std::span<const stagekit::Vec3> points,
               std::span<const std::uint32_t> corners);

    [[nodiscard]] std::size_t size() const { return (near_.size() + far_.size()) / 3; }
    [[nodiscard]] std::size_t bytes() const;
    [[nodiscard]] std::array<stagekit::Vec3, 3> operator[](std::size_t triangle) const;

private:
    using Point = std::array<std::uint16_t, 3>;

    stagekit::Vec3 low_;
    stagekit::Vec3 grain_;
    std::vector<Point> points_;
    std::vector<std::uint16_t> near_;
    std::vector<std::uint32_t> far_;
};

}  // namespace stageforge
