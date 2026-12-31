#pragma once

#include <array>
#include <string_view>

#include "scene/level.hpp"

namespace stageforge {

enum class ObjectKind {
    Spawn,
    Exit,
    Actor,
    Door,
    Chest,
    Area,
    Model,
    Creature,
    NumberedExit,
    Light,
    PathPoint,
    Lamp,
    Prop
};
inline constexpr std::array<std::string_view, 13> kKindNames{
    "spawn",    "exit",         "actor", "door",      "chest", "area", "model",
    "creature", "numberedExit", "light", "pathPoint", "lamp",  "prop"};

[[nodiscard]] ObjectKind kindOf(const Object& object);
[[nodiscard]] inline std::string_view nameOf(ObjectKind kind) {
    return kKindNames[static_cast<std::size_t>(kind)];
}

}  // namespace stageforge
