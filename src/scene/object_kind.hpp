#pragma once

#include <array>
#include <string_view>

#include "scene/scene.hpp"

namespace stageforge {

enum class ObjectKind { Spawn, Exit, Actor, Door, Chest, Area, Model, NumberedExit, Light };
inline constexpr std::array<std::string_view, 9> kKindNames{
    "spawn", "exit", "actor", "door", "chest", "area", "model", "numberedExit", "light"};

[[nodiscard]] ObjectKind kindOf(const Object& object);
[[nodiscard]] inline std::string_view nameOf(ObjectKind kind) {
    return kKindNames[static_cast<std::size_t>(kind)];
}

}  // namespace stageforge
