#include "scene/air_tables.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace stageforge {
namespace {

using stagekit::Tone;
using stagekit::Vec3;

constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kEyeHeight = 2;
constexpr std::size_t kLightWide = 128;
constexpr std::size_t kLightHigh = 32;
constexpr std::size_t kAgainWide = 32;
constexpr std::size_t kAgainHigh = 16;
constexpr int kLightSteps = 32;
constexpr int kGatherSteps = 20;
constexpr int kSkySteps = 24;
constexpr int kTurns = 8;
constexpr float kHighest = 0.999F;
constexpr float kEven = 1 / (4 * kPi);

template <typename Make>
Tone tone(Make make) {
    return {make(0U), make(1U), make(2U)};
}

struct Spot {
    float height = 0;
    Vec3 up;
};

Spot spotAlong(float radius, float height, const Vec3& direction, float way) {
    const Vec3 at = Vec3{0, radius + height, 0} + direction * way;
    const float size = stagekit::length(at);
    return {std::fmax(size - radius, 0.0F), at * (1 / size)};
}

float thinPhase(float cosine) { return 3 / (16 * kPi) * (1 + cosine * cosine); }

float hazePhase(float cosine, float forward) {
    const float square = forward * forward;
    const float spread = std::fmax(1 + square - 2 * forward * cosine, 1e-6F);
    return 3 / (8 * kPi) * (1 - square) * (1 + cosine * cosine) /
           ((2 + square) * spread * std::sqrt(spread));
}

float middleOf(std::size_t at, std::size_t count) {
    return static_cast<float>(at) / static_cast<float>(count - 1);
}

float edgeOf(float radius, float height) {
    return -std::sqrt(height * (2 * radius + height)) / (radius + height);
}

float passed(float lost, float left, float size) { return lost > 0 ? (1 - left) / lost : size; }

}  // namespace

Tone AirTables::Table::at(float across, float up) const {
    const float x = std::clamp(across, 0.0F, 1.0F) * static_cast<float>(wide - 1);
    const float y = std::clamp(up, 0.0F, 1.0F) * static_cast<float>(high - 1);
    const std::size_t left = std::min(static_cast<std::size_t>(x), wide - 2);
    const std::size_t low = std::min(static_cast<std::size_t>(y), high - 2);
    const float right = x - static_cast<float>(left);
    const float above = y - static_cast<float>(low);
    const Tone* row = &values[low * wide + left];
    const Tone* next = row + wide;
    return tone([&](std::size_t c) {
        return std::lerp(std::lerp(row[0][c], row[1][c], right),
                         std::lerp(next[0][c], next[1][c], right), above);
    });
}

AirTables::AirTables(const stagekit::Air& air)
    : air_(air), light_(lightTable()), again_(againTable()) {}

AirTables::Air AirTables::airAt(float height) const {
    const float thin = std::exp(-height / air_.thinFade);
    const float haze = std::exp(-height / air_.hazeFade);
    const float ozone =
        std::fmax(1 - 2 * std::fabs(height - air_.ozoneHeight) / air_.ozoneWidth, 0.0F);
    Air out;
    out.thin = tone([&](std::size_t c) { return air_.thin[c] * thin; });
    out.haze = tone([&](std::size_t c) { return (air_.haze[c] - air_.hazeLost[c]) * haze; });
    out.lost = tone(
        [&](std::size_t c) { return out.thin[c] + air_.haze[c] * haze + air_.ozone[c] * ozone; });
    return out;
}

float AirTables::wayOut(float height, float rise) const {
    const float along = (air_.planetRadius + height) * rise;
    const float over = (air_.height - height) * (2 * air_.planetRadius + air_.height + height);
    return std::sqrt(along * along + over) - along;
}

bool AirTables::meetsGround(float height, float rise) const {
    const float along = (air_.planetRadius + height) * rise;
    return rise < 0 && along * along >= height * (2 * air_.planetRadius + height);
}

Tone AirTables::leftAlong(float height, float rise, float way) const {
    const float radius = air_.planetRadius + height;
    const float size = way / kLightSteps;
    Tone depth{};
    for (int step = 0; step < kLightSteps; ++step) {
        const float along = (static_cast<float>(step) + 0.5F) * size;
        const float over = along * along + 2 * along * radius * rise;
        const float climbed = over / (std::sqrt(radius * radius + over) + radius);
        const Air air = airAt(std::fmax(height + climbed, 0.0F));
        depth = tone([&](std::size_t c) { return depth[c] + air.lost[c] * size; });
    }
    return tone([&](std::size_t c) { return std::exp(-depth[c]); });
}

AirTables::Table AirTables::lightTable() const {
    Table out{kLightWide, kLightHigh, {}};
    out.values.reserve(kLightWide * kLightHigh);
    for (std::size_t row = 0; row < kLightHigh; ++row) {
        const float up = std::min(middleOf(row, kLightHigh), kHighest);
        const float height = up * up * air_.height;
        const float shortest = air_.height - height;
        const float longest = wayOut(height, edgeOf(air_.planetRadius, height));
        const float over = shortest * (2 * air_.planetRadius + air_.height + height);
        for (std::size_t column = 0; column < kLightWide; ++column) {
            const float way = std::lerp(shortest, longest, middleOf(column, kLightWide));
            const float rise = (over - way * way) / (2 * (air_.planetRadius + height) * way);
            out.values.push_back(leftAlong(height, std::clamp(rise, -1.0F, 1.0F), way));
        }
    }
    return out;
}

Tone AirTables::lightLeft(float height, float rise) const {
    if (meetsGround(height, rise)) {
        return {};
    }
    const float shortest = air_.height - height;
    const float longest = wayOut(height, edgeOf(air_.planetRadius, height));
    return light_.at((wayOut(height, rise) - shortest) / std::fmax(longest - shortest, 1.0F),
                     std::sqrt(height / air_.height));
}

AirTables::Table AirTables::againTable() const {
    Table out{kAgainWide, kAgainHigh, {}};
    out.values.reserve(kAgainWide * kAgainHigh);
    for (std::size_t row = 0; row < kAgainHigh; ++row) {
        const float up = std::min(middleOf(row, kAgainHigh), kHighest);
        for (std::size_t column = 0; column < kAgainWide; ++column) {
            const float rise = middleOf(column, kAgainWide) * 2 - 1;
            const Vec3 toLight{std::sqrt(1 - rise * rise), rise, 0};
            Gathered all;
            for (int turn = 0; turn < kTurns * kTurns; ++turn) {
                const float y = (static_cast<float>(turn / kTurns) + 0.5F) * 2 / kTurns - 1;
                const float angle = (static_cast<float>(turn % kTurns) + 0.5F) * 2 * kPi / kTurns;
                const float flat = std::sqrt(1 - y * y);
                const Gathered one =
                    gather(up * up * air_.height,
                           {flat * std::cos(angle), y, flat * std::sin(angle)}, toLight);
                all.light = tone([&](std::size_t c) { return all.light[c] + one.light[c]; });
                all.share = tone([&](std::size_t c) { return all.share[c] + one.share[c]; });
            }
            constexpr float kCount = kTurns * kTurns;
            out.values.push_back(tone([&](std::size_t c) {
                return all.light[c] / kCount / (1 - all.share[c] / kCount);
            }));
        }
    }
    return out;
}

AirTables::Gathered AirTables::gather(float height, const Vec3& direction,
                                      const Vec3& toLight) const {
    const float along = (air_.planetRadius + height) * direction.y;
    const float below = height * (2 * air_.planetRadius + height);
    const float way = meetsGround(height, direction.y)
                          ? -along - std::sqrt(std::fmax(along * along - below, 0.0F))
                          : wayOut(height, direction.y);
    const float size = way / kGatherSteps;
    Gathered out;
    Tone through{1, 1, 1};
    for (int step = 0; step < kGatherSteps; ++step) {
        const Spot spot = spotAlong(air_.planetRadius, height, direction,
                                    (static_cast<float>(step) + 0.5F) * size);
        const Air air = airAt(spot.height);
        const Tone lit = lightLeft(spot.height, stagekit::dot(spot.up, toLight));
        for (std::size_t c = 0; c < through.size(); ++c) {
            const float left = std::exp(-air.lost[c] * size);
            const float sent =
                through[c] * (air.thin[c] + air.haze[c]) * passed(air.lost[c], left, size);
            out.light[c] += sent * lit[c] * kEven;
            out.share[c] += sent;
            through[c] *= left;
        }
    }
    return out;
}

Tone AirTables::again(float height, float rise) const {
    const Tone glow = again_.at(rise * 0.5F + 0.5F, std::sqrt(height / air_.height));
    return tone([&](std::size_t c) { return glow[c] * (1 + air_.glowAgain); });
}

Tone AirTables::sky(const Vec3& direction, const Vec3& toLight) const {
    const float way = wayOut(kEyeHeight, direction.y);
    const float cosine = stagekit::dot(direction, toLight);
    const float thin = thinPhase(cosine);
    const float haze = hazePhase(cosine, air_.hazeForward);
    Tone out{};
    Tone through{1, 1, 1};
    for (int step = 0; step < kSkySteps; ++step) {
        const float from = static_cast<float>(step) / kSkySteps;
        const float to = static_cast<float>(step + 1) / kSkySteps;
        const float size = way * (to * to - from * from);
        const Spot spot =
            spotAlong(air_.planetRadius, kEyeHeight, direction, way * from * from + size / 2);
        const Air air = airAt(spot.height);
        const float rise = stagekit::dot(spot.up, toLight);
        const Tone lit = lightLeft(spot.height, rise);
        const Tone again = this->again(spot.height, rise);
        for (std::size_t c = 0; c < out.size(); ++c) {
            const float left = std::exp(-air.lost[c] * size);
            const float sent = lit[c] * (air.thin[c] * thin + air.haze[c] * haze) +
                               again[c] * (air.thin[c] + air.haze[c]);
            out[c] += through[c] * sent * passed(air.lost[c], left, size);
            through[c] *= left;
        }
    }
    return out;
}

}  // namespace stageforge
