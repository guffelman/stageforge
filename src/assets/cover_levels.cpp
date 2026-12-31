#include "assets/cover_levels.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace stageforge {
namespace {

using stagekit::Image;

Image coverOf(const Image& full, float cut) {
    Image out = full;
    for (stagekit::Color& texel : out.pixels) {
        texel[3] = static_cast<float>(texel[3]) / 255 >= cut ? 255 : 0;
    }
    return out;
}

Image halfCover(const Image& from) {
    Image out(from.width / 2, from.height / 2);
    const auto edgeOf = [](int step, int size, int half) { return step * size / half; };
    for (int y = 0; y < out.height; ++y) {
        for (int x = 0; x < out.width; ++x) {
            std::array<std::uint32_t, 4> covered{};
            std::array<std::uint32_t, 3> bare{};
            std::uint32_t count = 0;
            for (int row = edgeOf(y, from.height, out.height);
                 row < edgeOf(y + 1, from.height, out.height); ++row) {
                for (int column = edgeOf(x, from.width, out.width);
                     column < edgeOf(x + 1, from.width, out.width); ++column) {
                    const stagekit::Color& texel = from.at(column, row);
                    for (std::size_t channel = 0; channel < bare.size(); ++channel) {
                        covered[channel] += std::uint32_t{texel[channel]} * texel[3];
                        bare[channel] += texel[channel];
                    }
                    covered[3] += texel[3];
                    ++count;
                }
            }
            stagekit::Color& mean = out.at(x, y);
            for (std::size_t channel = 0; channel < bare.size(); ++channel) {
                mean[channel] = static_cast<std::uint8_t>(
                    covered[3] > 0 ? (covered[channel] + covered[3] / 2) / covered[3]
                                   : (bare[channel] + count / 2) / count);
            }
            mean[3] = static_cast<std::uint8_t>((covered[3] + count / 2) / count);
        }
    }
    return out;
}

}  // namespace

std::vector<Image> coverLevels(const Image& full, float cut) {
    std::vector<Image> out;
    Image last = coverOf(full, cut);
    while (last.width > 1 && last.height > 1) {
        last = halfCover(last);
        out.push_back(last);
    }
    return out;
}

}  // namespace stageforge
