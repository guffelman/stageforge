#include "scene/lamp_grid.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

#include "scene/place.hpp"

namespace stageforge {
namespace {

using stagekit::PlaceLamp;
using stagekit::Vec3;

float cosine(float degrees) { return std::cos(degrees * std::numbers::pi_v<float> / 180); }

GridLamp gridLamp(const PlaceLamp& lamp) {
    const auto& [r, g, b] = lamp.color;
    const float outer = cosine(lamp.outerCone);
    return {{lamp.position.x, lamp.position.y, lamp.position.z, lamp.reach * kUnitsPerMeter},
            {r, g, b, std::fmax(cosine(lamp.innerCone), outer + 0.001F)},
            {lamp.direction.x, lamp.direction.y, lamp.direction.z,
             lamp.outerCone >= 180 ? -2.0F : outer}};
}

std::pair<std::size_t, std::size_t> cellsAcross(float middle, float reach) {
    const auto cell = [](float at) {
        const float most = static_cast<float>(LampGrid::kSide);
        return static_cast<std::size_t>(std::clamp(at / LampGrid::kCell, 0.0F, most));
    };
    const float end = middle + reach;
    return {cell(middle - reach), end < 0 ? 0 : std::min(cell(end) + 1, LampGrid::kSide)};
}

}  // namespace

PlaceLamp standing(PlaceLamp lamp, const stagekit::Matrix& place) {
    lamp.position = place.point(lamp.position * kUnitsPerMeter);
    lamp.direction = stagekit::normalized(place.direction(lamp.direction));
    return lamp;
}

LampGrid::LampGrid(std::span<const PlaceLamp> placed, const Vec3& eye)
    : lamps(1), cells(kSide * kSide * 2) {
    constexpr float kHalf = kCell * static_cast<float>(kSide) / 2;
    corner = {std::floor((eye.x - kHalf) / kCell) * kCell,
              std::floor((eye.z - kHalf) / kCell) * kCell};
    std::vector<const PlaceLamp*> nearest;
    std::ranges::transform(placed, std::back_inserter(nearest),
                           [](const PlaceLamp& lamp) { return &lamp; });
    std::ranges::sort(nearest, {}, [&](const PlaceLamp* lamp) {
        return stagekit::length(lamp->position - eye);
    });
    std::vector<std::vector<std::uint32_t>> held(kSide * kSide);
    for (const PlaceLamp* lamp : nearest) {
        const float reach = lamp->reach * kUnitsPerMeter;
        const auto [left, right] = cellsAcross(lamp->position.x - corner[0], reach);
        const auto [top, bottom] = cellsAcross(lamp->position.z - corner[1], reach);
        const auto index = static_cast<std::uint32_t>(lamps.size());
        bool isHeld = false;
        for (std::size_t row = top; row < bottom; ++row) {
            for (std::size_t column = left; column < right; ++column) {
                std::vector<std::uint32_t>& cell = held[row * kSide + column];
                if (cell.size() < kMostPerCell) {
                    cell.push_back(index);
                    isHeld = true;
                }
            }
        }
        if (isHeld) {
            lamps.push_back(gridLamp(*lamp));
        }
    }
    for (std::size_t at = 0; at < held.size(); ++at) {
        cells[at * 2] = static_cast<std::uint32_t>(cells.size());
        cells[at * 2 + 1] = static_cast<std::uint32_t>(held[at].size());
        cells.insert(cells.end(), held[at].begin(), held[at].end());
    }
}

}  // namespace stageforge
