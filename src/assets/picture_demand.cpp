#include "assets/picture_demand.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace stageforge {
namespace {

constexpr float kTexelsPerPixel = 2;
constexpr float kLeftShort = 0.01F;
constexpr float kPointFrom = 65536;
constexpr float kPointSide = 256;

}  // namespace

void PictureDemand::add(float uvAreaPerPixel, float pixels) {
    const float stretched = std::sqrt(kTexelsPerPixel / uvAreaPerPixel);
    const float side = stretched < kPointFrom ? stretched : kPointSide;
    const float step =
        std::clamp(std::floor(std::log2(side)), 0.0F, static_cast<float>(steps_.size() - 1));
    Step& one = steps_[static_cast<std::size_t>(step)];
    one.pixels += pixels;
    one.side = std::fmax(one.side, side);
}

float PictureDemand::side() const {
    const float all =
        std::accumulate(steps_.begin(), steps_.end(), 0.0F,
                        [](float sum, const Step& step) { return sum + step.pixels; });
    float left = all * kLeftShort;
    for (auto step = steps_.rbegin(); step != steps_.rend(); ++step) {
        left -= step->pixels;
        if (left < 0) {
            return step->side;
        }
    }
    return 0;
}

}  // namespace stageforge
