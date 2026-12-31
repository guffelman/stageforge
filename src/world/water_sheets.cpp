#include "world/water_sheets.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <span>

#include "scene/place.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Vec3;

constexpr std::size_t kSheetTriangles = 512;
constexpr float kEndlessReach = 100000;

void add(WaterSheets& out, float height, std::span<const WaterTriangle> triangles) {
    WaterSheet sheet{.first = out.corners.size(), .height = height * kUnitsPerMeter};
    Bounds box;
    for (const WaterTriangle& triangle : triangles) {
        for (const auto& [x, z] : triangle.points) {
            const Vec3 at = Vec3{x, height, z} * kUnitsPerMeter;
            box.add(at);
            out.corners.push_back({at.x, at.y, at.z});
        }
    }
    sheet.count = out.corners.size() - sheet.first;
    sheet.middle = box.center();
    sheet.radius = stagekit::length(box.size()) / 2;
    out.sheets.push_back(sheet);
}

std::vector<WaterTriangle> ringAround(const std::vector<WaterTriangle>& surface) {
    Bounds box;
    for (const WaterTriangle& triangle : surface) {
        for (const auto& [x, z] : triangle.points) {
            box.add({x, 0, z});
        }
    }
    if (box.empty()) {
        box.add({});
    }
    const auto cornersOf = [&](float reach) {
        const Vec3 low = box.low - Vec3{reach, 0, reach};
        const Vec3 high = box.high + Vec3{reach, 0, reach};
        return std::array<std::array<float, 2>, 4>{
            {{low.x, low.z}, {high.x, low.z}, {high.x, high.z}, {low.x, high.z}}};
    };
    const auto near = cornersOf(0);
    const auto far = cornersOf(kEndlessReach);
    std::vector<WaterTriangle> out;
    for (std::size_t side = 0; side < near.size(); ++side) {
        const std::size_t next = (side + 1) % near.size();
        out.push_back({{near[side], far[side], far[next]}});
        out.push_back({{near[side], far[next], near[next]}});
    }
    return out;
}

}  // namespace

WaterSheets sheetsOf(const std::vector<WorldWater>& waters) {
    std::vector<const WorldWater*> sorted;
    std::ranges::transform(waters, std::back_inserter(sorted),
                           [](const WorldWater& water) { return &water; });
    std::ranges::stable_sort(sorted, std::greater(), &WorldWater::height);
    WaterSheets out;
    for (const WorldWater* water : sorted) {
        const std::span<const WaterTriangle> all = water->surface;
        for (std::size_t first = 0; first < all.size(); first += kSheetTriangles) {
            const std::size_t count = std::min(kSheetTriangles, all.size() - first);
            add(out, water->height, all.subspan(first, count));
        }
        if (water->isEndless) {
            for (const WaterTriangle& triangle : ringAround(water->surface)) {
                add(out, water->height, {&triangle, 1});
            }
        }
    }
    return out;
}

}  // namespace stageforge
