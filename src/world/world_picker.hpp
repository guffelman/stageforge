#pragma once

#include <optional>
#include <vector>

#include "scene/camera.hpp"
#include "world/world_stream.hpp"

namespace stageforge {

struct StockHit {
    float distance = 0;
    StockRef object;
};

struct StockPick {
    float farthest = 0;
    bool boxes = false;
};

[[nodiscard]] std::optional<StockHit> hitWorld(WorldStream& stream, const Ray& ray,
                                               const StockPick& pick);
[[nodiscard]] std::vector<StockRef> stockInside(WorldStream& stream, const ScreenBox& area,
                                                const CameraView& camera, std::size_t limit);
[[nodiscard]] std::vector<StockRef> wholeOf(const WorldStream& stream, const StockRef& piece);

}  // namespace stageforge
