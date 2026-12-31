#include "world/water_map.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>

#include "scene/place.hpp"
#include "world/water_tone.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Vec3;

constexpr int kSide = 256;
constexpr int kStride = 32;
constexpr std::size_t kSideCells = std::size_t{kSide} * kSide;
constexpr float kDry = -1e9F;
constexpr float kTestPath = 0.25F;
constexpr float kFaintest = 0.02F;
constexpr float kSeaLeaning = 0.0155F;
constexpr float kCalmLeaning = 0.0005F;
constexpr std::int32_t kNoWater = -1;

struct LevelSize {
    float cell = 1;
    int block = 1;
};
constexpr std::array<LevelSize, 5> kSizes{{{0.5F, 8}, {2, 2}, {8, 2}, {32, 1}, {128, 1}}};
constexpr std::size_t kHeaders = kSizes.size() + 1;

float packed(const std::array<float, 3>& shares) {
    float out = 0;
    for (const float share : shares) {
        out = out * 256 + std::round(std::clamp(share, 0.0F, 1.0F) * 255);
    }
    return out;
}

float clearShare(float seen) {
    if (seen <= 0) {
        return 0;
    }
    const float depth =
        -kTestPath / std::log(std::fmin(seen * (1 - kFaintest) + kFaintest, 0.99999F));
    return std::clamp((std::log2(depth) + 6) * 16, 1.0F, 255.0F) / 255;
}

Float4 cellOf(float height, const WaterTone& tone, bool isSea) {
    return {height * kUnitsPerMeter, packed(tone.color),
            packed({clearShare(tone.seen[0]), clearShare(tone.seen[1]), clearShare(tone.seen[2])}),
            isSea ? kSeaLeaning : kCalmLeaning};
}

Bounds boxOf(const WaterTriangle& triangle) {
    Bounds out;
    for (const auto& [x, z] : triangle.points) {
        out.add({x, 0, z});
    }
    return out;
}

bool meets(const Bounds& box, const WaterGrid& grid) {
    return box.high.x >= grid.x &&
           box.low.x <= grid.x + grid.stepX * static_cast<float>(grid.width) &&
           box.high.z >= grid.z &&
           box.low.z <= grid.z + grid.stepZ * static_cast<float>(grid.height);
}

}  // namespace

bool WaterMap::look(const std::shared_ptr<const WorldInfo>& world, const Vec3& eye,
                    const Vec3& origin) {
    const bool isNew = world != world_;
    if (isNew) {
        world_ = world;
        open();
    }
    if (waters_.empty()) {
        return isNew;
    }
    bool changes = isNew || origin != origin_;
    bool isFilled = false;
    origin_ = origin;
    for (std::size_t at = 0; at < levels_.size(); ++at) {
        const float cell = kSizes[at].cell;
        const auto cornerOf = [&](float place) {
            const float strides = std::round(place / kUnitsPerMeter / cell / kStride);
            return static_cast<int>(strides) * kStride - kSide / 2;
        };
        const std::array<int, 2> corner{cornerOf(eye.x), cornerOf(eye.z)};
        Level& level = levels_[at];
        const bool isFar = !level.isMade || std::abs(level.corner[0] - corner[0]) > kStride ||
                           std::abs(level.corner[1] - corner[1]) > kStride;
        if (isFar || (level.corner != corner && !isFilled)) {
            isFilled = true;
            level = {corner, true};
            fill(at, {static_cast<float>(corner[0]) * cell, static_cast<float>(corner[1]) * cell,
                      cell, cell, kSide, kSide});
            changes = true;
        }
        const float unit = cell * kUnitsPerMeter;
        cells_[at] = {static_cast<float>(level.corner[0]) * unit - origin.x,
                      static_cast<float>(level.corner[1]) * unit - origin.z, unit, 0};
    }
    return changes;
}

void WaterMap::open() {
    waters_.clear();
    cells_.clear();
    levels_.fill({});
    if (world_ == nullptr || world_->waters.empty()) {
        return;
    }
    for (const WorldWater& water : world_->waters) {
        Bounds area;
        for (const WaterTriangle& triangle : water.surface) {
            area.merge(boxOf(triangle));
        }
        waters_.push_back({&water, area});
    }
    std::ranges::stable_sort(waters_, {}, [](const Painted& one) { return one.water->height; });
    cells_.assign(kHeaders + kSizes.size() * kSideCells, {kDry, 0, 0, 0});
    const auto sea = std::ranges::find_if(waters_.rbegin(), waters_.rend(),
                                          [](const Painted& one) { return one.water->isEndless; });
    if (sea != waters_.rend()) {
        const WorldWater& water = *sea->water;
        const float far = kSizes.back().cell * kSide * kStride;
        cells_[kSizes.size()] =
            cellOf(water.height, toneAt(*world_, water, far, far, kTestPath), true);
    }
}

void WaterMap::fill(std::size_t level, const WaterGrid& grid) {
    std::vector<std::int32_t> waters(kSideCells, kNoWater);
    for (std::size_t at = 0; at < waters_.size(); ++at) {
        const auto& [water, area] = waters_[at];
        const auto put = [&](int y, int left, int right) {
            const auto row = waters.begin() + static_cast<std::ptrdiff_t>(y) * kSide;
            std::fill(row + left, row + std::max(left, right), static_cast<std::int32_t>(at));
        };
        if (water->isEndless) {
            eachRowAround(grid, *water, put);
        }
        if (water->surface.empty() || !meets(area, grid)) {
            continue;
        }
        for (const WaterTriangle& triangle : water->surface) {
            if (meets(boxOf(triangle), grid)) {
                eachRow(grid, triangle, put);
            }
        }
    }
    color(std::span(cells_).subspan(kHeaders + level * kSideCells, kSideCells), waters, grid,
          kSizes[level].block);
}

void WaterMap::color(std::span<Float4> cells, std::span<const std::int32_t> waters,
                     const WaterGrid& grid, int block) const {
    const auto fillBlock = [&](int left, int top) {
        const float x =
            grid.x + (static_cast<float>(left) + static_cast<float>(block) / 2) * grid.stepX;
        const float z =
            grid.z + (static_cast<float>(top) + static_cast<float>(block) / 2) * grid.stepZ;
        std::int32_t last = kNoWater;
        Float4 cell{kDry, 0, 0, 0};
        if (world_->waterColors) {
            cell = cellOf(0, toneAt(*world_, x, z, kTestPath), false);
            cell[0] = kDry;
        }
        const Float4 dry = cell;
        for (int y = top; y < top + block; ++y) {
            for (int at = left; at < left + block; ++at) {
                const auto index = static_cast<std::size_t>(y * kSide + at);
                if (waters[index] == kNoWater) {
                    cells[index] = dry;
                    continue;
                }
                if (waters[index] != last) {
                    last = waters[index];
                    const WorldWater& water = *waters_[static_cast<std::size_t>(last)].water;
                    cell = cellOf(water.height, toneAt(*world_, water, x, z, kTestPath),
                                  water.isEndless);
                }
                cells[index] = cell;
            }
        }
    };
    for (int top = 0; top < kSide; top += block) {
        for (int left = 0; left < kSide; left += block) {
            fillBlock(left, top);
        }
    }
}

}  // namespace stageforge
