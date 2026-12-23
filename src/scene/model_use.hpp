#pragma once

#include <array>
#include <string_view>

namespace stageforge {

enum class ModelUse { Solid, Shown, Water, Barrier };
inline constexpr std::array<std::string_view, 4> kModelUses{"solid", "shown", "water", "barrier"};

[[nodiscard]] ModelUse readUse(std::string_view name);
[[nodiscard]] constexpr std::string_view nameOf(ModelUse use) {
    return kModelUses[static_cast<std::size_t>(use)];
}

}  // namespace stageforge
