#include "scene/near_air.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <utility>

namespace stageforge {
namespace {

using stagekit::Tone;

constexpr std::size_t kWide = 32;
constexpr std::size_t kHigh = 33;
constexpr std::size_t kTones = 5;
constexpr int kStepsPerCell = 2;
constexpr float kFarthest = 20000;

float thickness(const stagekit::Air& air, const stagekit::AirNear& near, float height, float away) {
    const float up = std::clamp((height - air.nearFrom) / near.over, 0.0F, 1.0F);
    const float far = std::clamp(away / air.nearReach, 0.0F, 1.0F);
    const float grown = far / (far + near.bend * (1 - far));
    return std::lerp(near.low, air.nearHigh, up) * std::lerp(1.0F, near.far, grown);
}

float awayAt(std::size_t column) {
    const float share = static_cast<float>(column) / (kWide - 1);
    return share * share * kFarthest;
}

float riseAt(std::size_t row) {
    const float share = static_cast<float>(row) * 2 / (kHigh - 1) - 1;
    return share * std::fabs(share);
}

class Words {
public:
    Words() { words_.reserve(kTones * 4 + kWide * kHigh * 2); }

    void add(float value) { words_.push_back(std::bit_cast<std::uint32_t>(value)); }

    void add(const Tone& tone, float last) {
        std::ranges::for_each(tone, [&](float value) { add(value); });
        add(last);
    }

    [[nodiscard]] std::vector<std::uint32_t> take() { return std::move(words_); }

private:
    std::vector<std::uint32_t> words_;
};

void addWays(const stagekit::Air& air, const stagekit::AirNear& near, float height, float rise,
             Words& out) {
    float thin = 0;
    float haze = 0;
    for (std::size_t column = 0; column < kWide; ++column) {
        const float from = awayAt(column > 0 ? column - 1 : 0);
        const float size = (awayAt(column) - from) / kStepsPerCell;
        for (int step = 0; step < kStepsPerCell; ++step) {
            const float away = from + (static_cast<float>(step) + 0.5F) * size;
            const float here = std::fmax(height + away * rise, 0.0F);
            const float amount = thickness(air, near, here, away) * size;
            thin += std::exp(-here / air.thinFade) * amount;
            haze += std::exp(-here / air.hazeFade) * amount;
        }
        out.add(thin);
        out.add(haze);
    }
}

}  // namespace

std::vector<std::uint32_t> nearAirWords(const AirTables& tables, const DayLight& day,
                                        float eyeHeight) {
    if (!day.nearAir) {
        return {};
    }
    const stagekit::Air& air = tables.air();
    const float height = std::clamp(eyeHeight, 0.0F, air.height * 0.5F);
    const AirLight light = airLight(day, tables, height);
    Tone sent{};
    for (std::size_t at = 0; at < sent.size(); ++at) {
        sent[at] = air.haze[at] - air.hazeLost[at];
    }
    Words out;
    out.add(air.thin, kFarthest);
    out.add(air.haze, air.hazeForward);
    out.add(sent, 0);
    out.add(light.sun, 0);
    out.add(light.again, 0);
    for (std::size_t row = 0; row < kHigh; ++row) {
        addWays(air, *day.nearAir, height, riseAt(row), out);
    }
    return out.take();
}

}  // namespace stageforge
