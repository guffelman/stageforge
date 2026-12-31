#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "stagekit/utility/math.hpp"

namespace stageforge {

inline constexpr float kSolidMode = 2;
inline constexpr float kWireMode = 3;
inline constexpr float kSurfaceMode = 4;
inline constexpr float kGhostMode = 5;

inline constexpr std::uint64_t kAllShapes = ~std::uint64_t{0};
inline constexpr std::size_t kShapeBits = 64;

struct Instance {
    std::array<float, 12> place{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    std::array<float, 4> tint{};
    std::array<float, 4> ambient{};
    bool operator==(const Instance&) const = default;
};

enum class LightKind { Actor, Grass, Ground, Scenery, Baked, Place };

struct InstanceGroup {
    std::string key;
    unsigned room = 0;
    std::vector<Instance> instances;
    LightKind light = LightKind::Actor;
    std::span<const stagekit::Matrix> bones{};
    std::uint64_t visibleShapes = kAllShapes;
    float sight = 1;
};

}  // namespace stageforge
