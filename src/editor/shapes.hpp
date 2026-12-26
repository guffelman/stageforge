#pragma once

#include <array>
#include <string_view>

#include "scene/level.hpp"
#include "stagekit/level/model_use.hpp"

namespace stageforge {

struct Shape {
    std::string_view name;
    std::string_view title;
    std::string_view file;
    ModelUse use;
    float height;
};

inline constexpr std::array<Shape, 5> kShapes{{
    {"block", "Block", "block.glb", ModelUse::Solid, 0},
    {"water", "Water", "water.glb", ModelUse::Water, 100},
    {"room", "Room", "stone_room.glb", ModelUse::Solid, 10},
    {"doorway", "Doorway", "doorway.glb", ModelUse::Solid, 0},
    {"barrier", "Invisible barrier", "block.glb", ModelUse::Barrier, 0},
}};

[[nodiscard]] const Shape& findShape(std::string_view name);

}  // namespace stageforge
