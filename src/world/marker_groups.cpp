#include "world/marker_groups.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <unordered_map>
#include <utility>

namespace stageforge {
namespace {

constexpr int kFirstStep = 0;
constexpr int kLastStep = 24;

struct Cell {
    int x = 0;
    int z = 0;
    bool operator==(const Cell&) const = default;
};

struct CellHash {
    std::size_t operator()(const Cell& cell) const {
        const auto x = static_cast<std::uint32_t>(cell.x);
        const auto z = static_cast<std::uint32_t>(cell.z);
        return std::hash<std::uint64_t>{}((std::uint64_t{x} << 32U) | z);
    }
};

void grow(MapBox& box, const MapBox& other) {
    box.west = std::fmin(box.west, other.west);
    box.north = std::fmin(box.north, other.north);
    box.east = std::fmax(box.east, other.east);
    box.south = std::fmax(box.south, other.south);
}

}  // namespace

MarkerGroups::MarkerGroups(std::shared_ptr<const MarkerList> list, std::vector<bool> shownKinds)
    : list_(std::move(list)) {
    std::vector<MarkerGroup>& all = steps_[kFirstStep - 1];
    for (MarkerId marker = 0; marker < list_->size(); ++marker) {
        if (shownKinds.at(list_->kindOf(marker))) {
            const stagekit::Vec3& at = list_->at(marker).position;
            all.push_back({marker, 1, {at.x, at.z, at.x, at.z}});
        }
    }
    shown_ = all.size();
}

const std::vector<MarkerGroup>& MarkerGroups::apart(float meters) {
    if (steps_.empty()) {
        return steps_[kFirstStep - 1];
    }
    const auto step = static_cast<int>(
        std::clamp(std::ceil(std::log2(meters)), float{kFirstStep}, float{kLastStep}));
    for (int next = steps_.rbegin()->first + 1; next <= step; ++next) {
        steps_.emplace(next, joined(steps_.at(next - 1), std::ldexp(1.0F, next)));
    }
    return steps_.at(step);
}

std::vector<MarkerGroup> MarkerGroups::joined(const std::vector<MarkerGroup>& from,
                                              float meters) const {
    std::vector<MarkerGroup> order = from;
    std::ranges::sort(order, [](const MarkerGroup& a, const MarkerGroup& b) {
        return a.count != b.count ? a.count > b.count : a.marker < b.marker;
    });
    const auto positionOf = [&](const MarkerGroup& group) -> const stagekit::Vec3& {
        return list_->at(group.marker).position;
    };
    const auto cellOf = [&](const stagekit::Vec3& at) {
        return Cell{static_cast<int>(std::floor(at.x / meters)),
                    static_cast<int>(std::floor(at.z / meters))};
    };
    std::vector<MarkerGroup> out;
    std::unordered_map<Cell, std::vector<std::size_t>, CellHash> cells;
    for (const MarkerGroup& group : order) {
        const stagekit::Vec3& at = positionOf(group);
        const Cell cell = cellOf(at);
        std::size_t nearest = out.size();
        float least = meters;
        for (int z = cell.z - 1; z <= cell.z + 1; ++z) {
            for (int x = cell.x - 1; x <= cell.x + 1; ++x) {
                const auto found = cells.find({x, z});
                if (found == cells.end()) {
                    continue;
                }
                for (const std::size_t other : found->second) {
                    const stagekit::Vec3& there = positionOf(out[other]);
                    if (const float far = std::hypot(there.x - at.x, there.z - at.z); far < least) {
                        least = far;
                        nearest = other;
                    }
                }
            }
        }
        if (nearest < out.size()) {
            out[nearest].count += group.count;
            grow(out[nearest].around, group.around);
        } else {
            cells[cell].push_back(out.size());
            out.push_back(group);
        }
    }
    return out;
}

}  // namespace stageforge
