#include "render/sky_dome.hpp"

#include <cmath>
#include <cstddef>
#include <numbers>

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr std::size_t kWide = 48;
constexpr std::size_t kHigh = 32;
constexpr float kHalfTurn = std::numbers::pi_v<float> / 2;
constexpr float kLeastFlat = 1e-4F;

Vec3 flatToward(const Vec3& sun) {
    const float size = std::hypot(sun.x, sun.z);
    return size > kLeastFlat ? Vec3{sun.x / size, 0, sun.z / size} : Vec3{1, 0, 0};
}

Vec3 directionOf(std::size_t column, std::size_t row, const Vec3& sun) {
    const float across = static_cast<float>(column) / (kWide - 1);
    const float up = static_cast<float>(row) / (kHigh - 1);
    const float along = 1 - 2 * across * across;
    const float aside = std::sqrt(std::fmax(1 - along * along, 0.0F));
    const float climb = up * up * kHalfTurn;
    const Vec3 flat = sun * along + Vec3{-sun.z, 0, sun.x} * aside;
    return flat * std::cos(climb) + Vec3{0, std::sin(climb), 0};
}

}  // namespace

bool SkyDome::look(const PlaceLight& light) {
    const DayLight& day = light.day;
    if (light.air == air_ && day.toSun == toSun_ && day.skyTint == tint_ && day.clouds == clouds_ &&
        day.skyLux == lux_) {
        return false;
    }
    air_ = light.air;
    toSun_ = day.toSun;
    tint_ = day.skyTint;
    clouds_ = day.clouds;
    lux_ = day.skyLux;
    tones_.assign(1, {});
    if (air_ == nullptr) {
        return true;
    }
    tones_.clear();
    tones_.reserve(kTones);
    const Vec3 sun = flatToward(toSun_);
    for (std::size_t row = 0; row < kHigh; ++row) {
        for (std::size_t column = 0; column < kWide; ++column) {
            const stagekit::Tone seen = skyAt(day, *air_, directionOf(column, row, sun));
            tones_.push_back({seen[0], seen[1], seen[2], 0});
        }
    }
    return true;
}

}  // namespace stageforge
