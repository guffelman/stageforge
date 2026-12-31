#include "world/map_water.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>

#include "utility/hash.hpp"
#include "world/open_sea.hpp"
#include "world/water_grid.hpp"
#include "world/water_tone.hpp"

namespace stageforge {
namespace {

constexpr float kHalf = 0.5F;
constexpr float kSeaReach = 3;
constexpr int kSeaPixels = 1024;
constexpr std::uint64_t kPainting = 1;

struct KeyMaker {
    Hash hash;

    void add(float value) { hash.add(std::uint64_t{std::bit_cast<std::uint32_t>(value)}); }
    template <typename Values>
    void addAll(const Values& values) {
        for (const float value : values) {
            add(value);
        }
    }
};

}  // namespace

MapWater::MapWater(std::shared_ptr<const OpenPlace> place, const MapSquare& square, int samples)
    : place_(std::move(place)),
      world_(place_->world.get()),
      square_(square),
      samples_(samples),
      step_(square.size / static_cast<float>(samples)) {
    const std::vector<WorldWater>& waters = world_->waters;
    const WaterGrid grid{square.x, square.z, step_, step_, samples, samples};
    for (std::uint32_t at = 0; at < waters.size(); ++at) {
        const auto cover = [&](int y, int left, int right) {
            for (int x = left; x < right; ++x) {
                put(x, y, at + 1);
            }
        };
        for (const WaterTriangle& triangle : waters[at].surface) {
            eachRow(grid, triangle, cover);
        }
        if (waters[at].isEndless) {
            eachRowAround(grid, waters[at], cover);
        }
    }
}

void MapWater::put(int x, int y, std::uint32_t water) {
    if (isEmpty_) {
        isEmpty_ = false;
        waters_.resize(static_cast<std::size_t>(samples_) * static_cast<std::size_t>(samples_));
    }
    std::uint32_t& now = waters_[static_cast<std::size_t>(y * samples_ + x)];
    if (now == 0 || world_->waters[now - 1].height < world_->waters[water - 1].height) {
        now = water;
    }
}

std::optional<float> MapWater::height(int x, int y) const {
    const std::uint32_t water = at(x, y);
    if (water == 0) {
        return std::nullopt;
    }
    return place_->inScene({0, world_->waters[water - 1].height, 0}).y;
}

WaterTone MapWater::tone(int x, int y, float path) const {
    const std::uint32_t water = at(x, y);
    const float east = square_.x + (static_cast<float>(x) + kHalf) * step_;
    const float south = square_.z + (static_cast<float>(y) + kHalf) * step_;
    const float meters = place_->inGame({0, path, 0}).y - place_->origin.y;
    return water == 0 ? toneAt(*world_, east, south, meters)
                      : toneAt(*world_, world_->waters[water - 1], east, south, meters);
}

std::uint32_t MapWater::at(int x, int y) const {
    return isEmpty_ ? 0 : waters_[static_cast<std::size_t>(y * samples_ + x)];
}

MapSquare seaSquare(const MapSquare& whole) {
    const float reach = whole.size * kSeaReach;
    return {whole.x - reach, whole.z - reach, whole.size + 2 * reach};
}

stagekit::Image seaPicture(const WorldInfo& world, const MapSquare& square) {
    stagekit::Image out(kSeaPixels, kSeaPixels);
    const WorldWater* sea = endlessWater(world);
    if (sea == nullptr) {
        return out;
    }
    const float step = square.size / static_cast<float>(kSeaPixels);
    const DayLight day = clearNoon();
    for (int y = 0; y < out.height; ++y) {
        for (int x = 0; x < out.width; ++x) {
            const WaterTone tone =
                toneAt(world, *sea, square.x + (static_cast<float>(x) + kHalf) * step,
                       square.z + (static_cast<float>(y) + kHalf) * step,
                       std::numeric_limits<float>::infinity());
            out.at(x, y) = shownAs(under(tone, {}, day), day);
        }
    }
    return out;
}

std::uint64_t landKey(const WorldInfo& world) {
    KeyMaker key;
    key.hash.add(world.looks).add(std::uint64_t{world.waterColors ? 1U : 0U});
    for (const WorldWater& water : world.waters) {
        key.add(water.height);
        key.hash.add(std::uint64_t{water.isEndless ? 1U : 0U}).add(water.surface.size());
        for (const WaterTriangle& triangle : water.surface) {
            std::ranges::for_each(triangle.points, [&](const auto& point) { key.addAll(point); });
        }
    }
    return key.hash.value();
}

std::uint64_t waterKey(const WorldInfo& world) {
    KeyMaker key;
    key.hash.add(kPainting);
    for (const WorldWater& water : world.waters) {
        key.addAll(water.color);
        key.addAll(water.clearDepth);
    }
    if (world.waterColors) {
        const WaterColors& map = *world.waterColors;
        key.addAll(std::array{map.area.low.x, map.area.low.z, map.area.high.x, map.area.high.z});
        key.hash.add(static_cast<std::uint64_t>(map.width));
        std::ranges::for_each(map.color, [&](const auto& color) { key.addAll(color); });
        std::ranges::for_each(map.clearDepth, [&](const auto& depth) { key.addAll(depth); });
    }
    return key.hash.value();
}

}  // namespace stageforge
