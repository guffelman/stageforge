#include "world/marker_colors.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace stageforge {
namespace {

constexpr float kGoldenTurn = 0.618034F;
constexpr float kFirstTurn = 0.08F;
constexpr float kStrength = 0.62F;
constexpr float kBrightness = 0.96F;

float channel(float turn, float offset) {
    const float along = turn * 6 + offset;
    const float step = along - std::floor(along / 6) * 6;
    return kBrightness * (1 - kStrength * std::clamp(std::min(step, 4 - step), 0.0F, 1.0F));
}

}  // namespace

std::vector<std::array<float, 3>> colorsOf(const std::vector<stagekit::MarkerKind>& kinds) {
    std::vector<std::string> groups;
    std::vector<std::array<float, 3>> out;
    for (const stagekit::MarkerKind& kind : kinds) {
        const auto group = std::ranges::find(groups, kind.group);
        const float turn = kFirstTurn + kGoldenTurn * static_cast<float>(group - groups.begin());
        out.push_back({channel(turn, 5), channel(turn, 3), channel(turn, 1)});
        if (group == groups.end()) {
            groups.push_back(kind.group);
        }
    }
    return out;
}

}  // namespace stageforge
