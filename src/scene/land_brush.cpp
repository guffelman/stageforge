#include "scene/land_brush.hpp"

#include <algorithm>
#include <cmath>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

constexpr float kMinStrength = 0.05F;
constexpr float kClimbPerSecond = 1200;
constexpr float kBlendPerSecond = 10;

float fade(float distance, float radius) {
    const float share = std::min(distance / radius, 1.0F);
    const float left = 1 - share * share;
    return left * left;
}

float neighborHeight(const Land& land, int column, int row) {
    const auto at = [&](int across, int down) {
        return land
            .at(std::clamp(column + across, 0, Land::kCells),
                std::clamp(row + down, 0, Land::kCells))
            .height;
    };
    return (at(-1, 0) + at(1, 0) + at(0, -1) + at(0, 1)) / 4;
}

void addPaint(PaintShares& shares, Paint paint, float amount) {
    for (float& share : shares) {
        share *= 1 - amount;
    }
    shares[static_cast<std::size_t>(paint)] += amount;
}

}  // namespace

BrushKind readBrush(std::string_view name) {
    const auto found = std::ranges::find(kBrushNames, name);
    if (found == kBrushNames.end()) {
        stagekit::fail("there is no brush called {}", name);
    }
    return static_cast<BrushKind>(found - kBrushNames.begin());
}

void Brush::setRadius(float to) { radius = std::clamp(to, kMinRadius, kMaxRadius); }

void Brush::setStrength(float to) { strength = std::clamp(to, kMinStrength, 1.0F); }

void apply(const Brush& brush, const Dab& dab, Land& land) {
    const Land before = land;
    const float climb = brush.strength * kClimbPerSecond * dab.seconds;
    const float blend = 1 - std::exp(-brush.strength * kBlendPerSecond * dab.seconds);
    for (std::size_t index = 0; index < land.points().size(); ++index) {
        const int column = static_cast<int>(index) % Land::kPoints;
        const int row = static_cast<int>(index) / Land::kPoints;
        const stagekit::Vec3 position = before.position(column, row);
        const float share =
            fade(std::hypot(position.x - dab.center.x, position.z - dab.center.z), brush.radius);
        LandPoint& point = land.points()[index];
        switch (brush.kind) {
            case BrushKind::Raise: point.height += climb * share; break;
            case BrushKind::Lower: point.height -= climb * share; break;
            case BrushKind::Smooth:
                point.height +=
                    (neighborHeight(before, column, row) - point.height) * blend * share;
                break;
            case BrushKind::Flatten:
                point.height += (dab.level - point.height) * blend * share;
                break;
            case BrushKind::Paint: addPaint(point.shares, brush.paint, blend * share); break;
        }
    }
}

}  // namespace stageforge
