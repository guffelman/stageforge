#include "world/plant_block.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <random>
#include <utility>

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Scattered;
using stagekit::ScatterPatch;

constexpr std::uint64_t kRanks = 65536;

bool isWhole(const ScatterPatch& patch) {
    const auto& [low, high] = patch.box;
    return std::isfinite(low.x + low.y + low.z + high.x + high.y + high.z) && low.x <= high.x &&
           low.y <= high.y && low.z <= high.z && std::isfinite(patch.sizes[0] + patch.sizes[1]) &&
           patch.nearest >= 0 && patch.farthest > patch.nearest;
}

std::uint32_t pair(std::uint32_t low, std::uint32_t high) { return low | high << 16U; }

std::uint32_t four(std::uint8_t a, std::uint8_t b, std::uint8_t c, std::uint8_t d) {
    return pair(a | std::uint32_t{b} << 8U, c | std::uint32_t{d} << 8U);
}

PlantPiece pieceOf(const Scattered& from, std::uint32_t rank) {
    return {.across = pair(from.place[0], from.place[1]),
            .rise = pair(from.place[2], rank),
            .shape = four(static_cast<std::uint8_t>(from.lean[0]),
                          static_cast<std::uint8_t>(from.lean[1]), from.width, from.height),
            .look = four(from.color[0], from.color[1], from.color[2], from.turn)};
}

void addPieces(const std::vector<Scattered>& from, std::vector<PlantPiece>& out) {
    std::vector<std::uint32_t> order(from.size());
    std::mt19937 random(static_cast<std::uint32_t>(from.size()));
    for (std::uint32_t at = 0; at < order.size(); ++at) {
        const auto other = static_cast<std::uint32_t>(random() % (at + 1));
        order[at] = order[other];
        order[other] = at;
    }
    for (std::size_t at = 0; at < order.size(); ++at) {
        out.push_back(
            pieceOf(from[order[at]], static_cast<std::uint32_t>(at * kRanks / order.size())));
    }
}

}  // namespace

std::shared_ptr<const PlantBlock> buildPlants(RegionId region,
                                              const std::vector<ScatterPatch>& patches,
                                              const OpenPlace& open) {
    auto out = std::make_shared<PlantBlock>();
    out->region = region;
    for (const ScatterPatch& patch : patches) {
        if (!isWhole(patch)) {
            out->problems.push_back(
                std::format("a patch of {} has no usable box, sizes or distances", patch.model));
            continue;
        }
        if (patch.pieces.empty()) {
            continue;
        }
        const float farthest = std::fmin(patch.farthest, kFarthest);
        out->patches.push_back(
            {.model = patch.model,
             .box = {open.inScene(patch.box.low), open.inScene(patch.box.high)},
             .sizes = patch.sizes,
             .nearest = patch.nearest * kUnitsPerMeter,
             .fadeFrom = std::clamp(patch.fadeFrom, patch.nearest, farthest) * kUnitsPerMeter,
             .farthest = farthest * kUnitsPerMeter,
             .first = static_cast<std::uint32_t>(out->pieces.size()),
             .count = static_cast<std::uint32_t>(patch.pieces.size())});
        addPieces(patch.pieces, out->pieces);
    }
    return out;
}

std::uint32_t shownPieces(const PlantPatch& patch, float distance) {
    const float width = std::fmax(patch.farthest - patch.fadeFrom, 1.0F);
    const float share = std::clamp((patch.farthest - distance) / width, 0.0F, 1.0F);
    const float shown = std::ceil(static_cast<float>(patch.count) * share * (1 + kPlantFade));
    return std::min(patch.count, static_cast<std::uint32_t>(shown));
}

}  // namespace stageforge
