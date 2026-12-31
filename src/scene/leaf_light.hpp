#pragma once

namespace stageforge {

struct LeafLight {
    float front = 1;
    float through = 0;
};

[[nodiscard]] LeafLight leafLight(float clear);

}  // namespace stageforge
