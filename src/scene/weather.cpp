#include "scene/weather.hpp"

#include "scene/level.hpp"

namespace stageforge {
namespace {

constexpr std::uint32_t kRainUnderClouds = 0x0A0A0101;
constexpr std::int16_t kNoSwitches = -1;
constexpr stagekit::Vec3 kWholeLand{2.5F, 1, 2.5F};

}  // namespace

Object newWeather() {
    Object out;
    out.tag = level::kScaledList;
    out.name = "ky_tag0";
    out.params = kRainUnderClouds;
    out.angle = {kNoSwitches, 0, 0};
    out.scale = kWholeLand;
    return out;
}

}  // namespace stageforge
