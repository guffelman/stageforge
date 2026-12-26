#pragma once

#include <array>
#include <string_view>

#include "scene/level.hpp"
#include "stagekit/level/land.hpp"
#include "stagekit/utility/names.hpp"

namespace stageforge {

enum class BrushKind { Raise, Lower, Smooth, Flatten, Paint };
inline constexpr std::array<std::string_view, 5> kBrushNames{"raise", "lower", "smooth", "flatten",
                                                             "paint"};
[[nodiscard]] inline BrushKind readBrush(std::string_view name) {
    return stagekit::fromName<BrushKind>(kBrushNames, "brush", name);
}
[[nodiscard]] constexpr std::string_view nameOf(BrushKind value) {
    return kBrushNames[static_cast<std::size_t>(value)];
}

struct Brush {
    static constexpr float kMinRadius = 200;
    static constexpr float kMaxRadius = 4000;

    BrushKind kind = BrushKind::Raise;
    level::Paint paint = level::Paint::Dirt;
    float radius = 800;
    float strength = 0.5F;

    void setRadius(float to);
    void setStrength(float to);
};

struct Dab {
    stagekit::Vec3 center;
    float level = 0;
    float seconds = 0;
};

void apply(const Brush& brush, const Dab& dab, Land& land);

}  // namespace stageforge
