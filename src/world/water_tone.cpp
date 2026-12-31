#include "world/water_tone.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace stageforge {
namespace {

constexpr float kHalf = 0.5F;
constexpr float kFaintest = 0.02F;

using Triple = std::array<float, 3>;

struct Between {
    std::size_t low = 0;
    std::size_t high = 0;
    float share = 0;
};

Between between(float at, float from, float to, int count) {
    const float spot = (at - from) / (to - from) * static_cast<float>(count) - kHalf;
    const float inside = std::clamp(spot, 0.0F, static_cast<float>(count - 1));
    const float low = std::floor(inside);
    const auto first = static_cast<std::size_t>(low);
    return {first, std::min(first + 1, static_cast<std::size_t>(count - 1)), inside - low};
}

Triple seenThrough(const Triple& clearDepth, float path) {
    Triple out{};
    for (std::size_t channel = 0; channel < out.size(); ++channel) {
        const float seen = clearDepth[channel] > 0 ? std::exp(-path / clearDepth[channel]) : 0;
        out[channel] = std::fmax(seen - kFaintest, 0.0F) / (1 - kFaintest);
    }
    return out;
}

void add(Triple& total, const Triple& part, float share) {
    for (std::size_t channel = 0; channel < total.size(); ++channel) {
        total[channel] += part[channel] * share;
    }
}

float distanceTo(const stagekit::Bounds& area, float x, float z) {
    const float beside = std::fmax(std::fmax(area.low.x - x, x - area.high.x), 0.0F);
    const float beyond = std::fmax(std::fmax(area.low.z - z, z - area.high.z), 0.0F);
    return std::hypot(beside, beyond);
}

}  // namespace

WaterTone toneAt(const WorldInfo& world, const WorldWater& water, float x, float z, float path) {
    return world.waterColors ? toneAt(world, x, z, path)
                             : WaterTone{water.color, seenThrough(water.clearDepth, path)};
}

WaterTone toneAt(const WorldInfo& world, float x, float z, float path) {
    const WaterColors& map = *world.waterColors;
    const Between across = between(x, map.area.low.x, map.area.high.x, map.width);
    const Between down = between(z, map.area.low.z, map.area.high.z, map.height);
    WaterTone out;
    float fromLand = 0;
    for (const auto& [row, high] : {std::pair(down.low, 1 - down.share), {down.high, down.share}}) {
        for (const auto& [column, wide] :
             {std::pair(across.low, 1 - across.share), {across.high, across.share}}) {
            const std::size_t at = row * static_cast<std::size_t>(map.width) + column;
            add(out.color, map.color[at], high * wide);
            add(out.seen, seenThrough(map.clearDepth[at], path), high * wide);
            fromLand += world.openSea ? world.openSea->fromLand[at] * high * wide : 0;
        }
    }
    if (world.openSea) {
        const OpenSea& sea = *world.openSea;
        const float share = std::fmin((fromLand + distanceTo(map.area, x, z)) / sea.reach, 1.0F);
        const float open = share * share * (3 - 2 * share);
        const Triple seen = seenThrough(sea.clearDepth, path);
        for (std::size_t channel = 0; channel < out.color.size(); ++channel) {
            out.color[channel] = std::lerp(out.color[channel], sea.color[channel], open);
            out.seen[channel] = std::lerp(out.seen[channel], seen[channel], open);
        }
    }
    return out;
}

}  // namespace stageforge
