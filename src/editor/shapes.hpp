#pragma once

#include <array>
#include <string_view>

#include "scene/model_use.hpp"

namespace stageforge {

struct Shape {
    std::string_view name;
    std::string_view title;
    std::string_view file;
    ModelUse use;
    float height;
};

inline constexpr std::string_view kGroundFile = "ground.glb";
inline constexpr std::array<Shape, 3> kShapes{{
    {"block", "Block", "block.glb", ModelUse::Solid, 0},
    {"water", "Water", "water.glb", ModelUse::Water, 100},
    {"barrier", "Invisible barrier", "block.glb", ModelUse::Barrier, 0},
}};

[[nodiscard]] const Shape& findShape(std::string_view name);

}  // namespace stageforge
