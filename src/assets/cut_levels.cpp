#include "assets/cut_levels.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "assets/cover_levels.hpp"

namespace stageforge {
namespace {

using stagekit::Color;
using stagekit::Image;

constexpr std::size_t kAlpha = 3;
constexpr std::size_t kSteps = 256;

double coverOf(const Image& image, float cut) {
    const auto kept = std::ranges::count_if(image.pixels, [cut](const Color& texel) {
        return static_cast<float>(texel[kAlpha]) / 255 >= cut;
    });
    return static_cast<double>(kept) / static_cast<double>(image.pixels.size());
}

std::size_t edgeFor(const Image& image, double cover) {
    std::array<std::size_t, kSteps> counts{};
    for (const Color& texel : image.pixels) {
        ++counts[texel[kAlpha]];
    }
    const double wanted = cover * static_cast<double>(image.pixels.size());
    std::size_t best = kSteps - 1;
    double least = wanted;
    std::size_t kept = 0;
    for (std::size_t edge = kSteps - 1; edge > 0; --edge) {
        kept += counts[edge];
        const double miss = std::abs(static_cast<double>(kept) - wanted);
        if (counts[edge] > 0 && miss <= least) {
            least = miss;
            best = edge;
        }
    }
    return best;
}

}  // namespace

std::vector<Image> cutLevels(const Image& full, float cut) {
    const double cover = coverOf(full, cut);
    const auto lowest = static_cast<std::size_t>(std::ceil(cut * 255));
    std::vector<Image> out = coverLevels(full, cut);
    Image soft = full;
    for (Image& level : out) {
        soft = soft.scaled(level.width, level.height);
        const std::size_t edge = edgeFor(soft, cover);
        for (std::size_t at = 0; at < level.pixels.size(); ++at) {
            const std::size_t raised = soft.pixels[at][kAlpha] * lowest / edge;
            level.pixels[at][kAlpha] = static_cast<std::uint8_t>(std::min(raised, kSteps - 1));
        }
    }
    return out;
}

}  // namespace stageforge
