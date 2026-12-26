#pragma once

#include <vector>

#include "stagekit/link/live_game.hpp"

namespace stageforge {

struct StartPoint {
    unsigned room = 0;
    unsigned layer = 0;
    stagekit::Vec3 position;
    stagekit::Vec3 facing{0, 0, 1};
    float hour = 12;
    std::vector<stagekit::StageBit> bits;
};

}  // namespace stageforge
