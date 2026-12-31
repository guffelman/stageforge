#pragma once

#include <cstddef>
#include <vector>

#include "assets/room_mesh.hpp"

namespace stageforge {

struct PictureUse {
    std::size_t picture = 0;
    LayerUv uv;
    float cut = 0;
    bool isWhole = false;
};

[[nodiscard]] float pictureCut(const Batch& batch);
[[nodiscard]] std::vector<PictureUse> usesOf(const Batch& batch);

}  // namespace stageforge
