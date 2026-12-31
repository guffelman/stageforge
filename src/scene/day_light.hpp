#pragma once

#include <vector>

#include "stagekit/plugin/weather.hpp"
#include "utility/float4.hpp"

namespace stageforge {

struct DayLight {
    stagekit::Vec3 toSun;
    stagekit::Vec3 toLight;
    stagekit::Tone light{};
    stagekit::Tone zenith{};
    stagekit::Tone horizon{};
    stagekit::Tone above{};
    stagekit::Tone below{};
    float clouds = 0;
    float stars = 0;
    float fog = 0;
    float fogHeight = 0;
    float fogFade = 1;
    float rain = 0;
    float hour = 0;
    float exposure = 1;
};

[[nodiscard]] stagekit::WeatherHour weatherAt(const stagekit::Weather& weather, float hour);
[[nodiscard]] DayLight dayLight(const stagekit::WeatherHour& weather);

}  // namespace stageforge
