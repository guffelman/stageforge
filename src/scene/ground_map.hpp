#pragma once

#include <optional>
#include <vector>

#include "stagekit/formats/collision.hpp"

namespace stageforge {

class GroundMap {
public:
    GroundMap() = default;
    explicit GroundMap(const std::vector<stagekit::Triangle>& triangles);

    [[nodiscard]] std::optional<float> below(const stagekit::Vec3& point) const;

private:
    std::vector<stagekit::Triangle> triangles_;
    std::vector<std::vector<std::uint32_t>> cells_;
    stagekit::Bounds bounds_;
    float cellSize_ = 1;
};

}  // namespace stageforge
