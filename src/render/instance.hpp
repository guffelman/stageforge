#pragma once

#include <array>
#include <string>
#include <vector>

namespace stageforge {

struct Instance {
    std::array<float, 12> place{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    // Alpha from 0 to 1 blends the tint in, 2 is a solid box, 3 only its edges and 4 a surface.
    std::array<float, 4> tint{};
    // A plant's own light in rgb, negative for a share of the room's. Alpha is 0 for no plant or 1
    // + pose.
    std::array<float, 4> ambient{};
};

enum class LightKind { Actor, Grass, Ground };

struct InstanceGroup {
    std::string key;
    unsigned room = 0;
    std::vector<Instance> instances;
    LightKind light = LightKind::Actor;
};

}  // namespace stageforge
