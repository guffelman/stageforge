#pragma once

#include <array>
#include <cstdint>
#include <string_view>

#include "scene/level.hpp"
#include "stagekit/level/land.hpp"
#include "stagekit/utility/math.hpp"
#include "stagekit/utility/names.hpp"

namespace stageforge {

enum class Landform { Meadow, Hills, Mountains, Dunes, Snow };
inline constexpr std::array<std::string_view, 5> kLandformNames{"meadow", "hills", "mountains",
                                                                "dunes", "snow"};
[[nodiscard]] inline Landform readLandform(std::string_view name) {
    return stagekit::fromName<Landform>(kLandformNames, "kind of land", name);
}

struct Landscape {
    Landform form = Landform::Hills;
    std::uint32_t seed = 1;
    float height = 1;
    bool cliffs = false;
};

struct OpenSides {
    bool left = false;
    bool right = false;
    bool back = false;
    bool front = false;
};

[[nodiscard]] Land makeLand(const Landscape& landscape, const stagekit::Vec3& center,
                            const OpenSides& open);

}  // namespace stageforge
