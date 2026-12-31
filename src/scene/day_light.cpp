#include "scene/day_light.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace stageforge {
namespace {

using stagekit::Tone;
using stagekit::Vec3;
using stagekit::WeatherHour;

constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kDay = 24;
constexpr float kSunrise = 6.25F;
constexpr float kSunset = 20.25F;
constexpr float kSouthward = 0.4F;
constexpr float kSunLux = 110000;
constexpr float kMoonLux = 3.5F;
constexpr Tone kMoonTint{0.62F, 0.76F, 1};
constexpr Tone kAir{0.05F, 0.11F, 0.25F};
constexpr Tone kDayZenith{1300, 2700, 5900};
constexpr Tone kDayHorizon{5200, 6900, 9000};
constexpr Tone kDuskHorizon{2600, 1150, 420};
constexpr Tone kNightZenith{0.16F, 0.26F, 0.5F};
constexpr Tone kNightHorizon{0.5F, 0.52F, 0.62F};
constexpr float kGroundShare = 0.18F;
constexpr float kSkyShare = 0.08F;
constexpr float kMiddleGray = 0.13F;
constexpr float kDarkest = 0.75F;

float mix(float a, float b, float share) { return a + (b - a) * share; }

template <typename Make>
Tone tone(Make make) {
    return {make(0U), make(1U), make(2U)};
}

Tone mix(const Tone& a, const Tone& b, float share) {
    return tone([&](std::size_t at) { return mix(a[at], b[at], share); });
}

float ramp(float value, float from, float to) {
    const float share = std::clamp((value - from) / (to - from), 0.0F, 1.0F);
    return share * share * (3 - 2 * share);
}

float brightness(const Tone& color) {
    return 0.2126F * color[0] + 0.7152F * color[1] + 0.0722F * color[2];
}

Vec3 onPath(float share) {
    const float angle = share * kPi;
    return stagekit::normalized({std::cos(angle), std::sin(angle), std::sin(angle) * kSouthward});
}

float sinceSunset(float hour) { return std::fmod(hour - kSunset + kDay, kDay); }

WeatherHour mix(const WeatherHour& a, const WeatherHour& b, float hour, float share) {
    return {.hour = hour,
            .lightTint = mix(a.lightTint, b.lightTint, share),
            .light = mix(a.light, b.light, share),
            .skyTint = mix(a.skyTint, b.skyTint, share),
            .shade = mix(a.shade, b.shade, share),
            .haze = mix(a.haze, b.haze, share),
            .clouds = mix(a.clouds, b.clouds, share),
            .fog = mix(a.fog, b.fog, share),
            .fogHeight = mix(a.fogHeight, b.fogHeight, share),
            .fogFade = mix(a.fogFade, b.fogFade, share),
            .rain = mix(a.rain, b.rain, share)};
}

Tone sunlight(const WeatherHour& weather, float height) {
    const float air = (0.7F + 0.3F * std::min(weather.haze, 3.0F)) / (height + 0.06F);
    const float amount = kSunLux * weather.light * ramp(height, 0, 0.08F);
    return tone([&](std::size_t at) {
        return amount * weather.lightTint[at] * std::exp(-kAir[at] * air);
    });
}

Tone skyTone(const Tone& day, const Tone& night, const Tone& dusk, const WeatherHour& weather,
             float height) {
    const float daylight = ramp(height, -0.12F, 0.5F);
    const float evening = ramp(height, -0.16F, 0.02F) * (1 - ramp(height, 0.02F, 0.35F));
    return tone([&](std::size_t at) {
        return (day[at] * daylight + dusk[at] * evening) * weather.skyTint[at] + night[at];
    });
}

}  // namespace

WeatherHour weatherAt(const stagekit::Weather& weather, float hour) {
    const auto& hours = weather.hours;
    const auto next = std::ranges::upper_bound(hours, hour, {}, &WeatherHour::hour);
    const WeatherHour& after = next == hours.end() ? hours.front() : *next;
    const WeatherHour& before = next == hours.begin() ? hours.back() : *std::prev(next);
    const float span = std::fmod(after.hour - before.hour + kDay, kDay);
    const float passed = std::fmod(hour - before.hour + kDay, kDay);
    return mix(before, after, hour, span > 0 ? passed / span : 0);
}

DayLight dayLight(const WeatherHour& weather) {
    const float night = kDay - kSunset + kSunrise;
    const bool isDay = weather.hour >= kSunrise && weather.hour < kSunset;
    const float day = (weather.hour - kSunrise) / (kSunset - kSunrise);
    const Vec3 moon = onPath(sinceSunset(weather.hour) / night);
    DayLight out;
    out.toSun = isDay ? onPath(day) : moon * -1.0F;
    out.toLight = isDay ? out.toSun : moon;
    const float height = out.toSun.y;
    const float thin = 1 - 0.94F * weather.clouds * weather.clouds;
    const Tone moonlight = tone([&](std::size_t at) {
        return kMoonLux * weather.light * weather.lightTint[at] * kMoonTint[at] *
               ramp(moon.y, 0, 0.15F);
    });
    const Tone clear = isDay ? sunlight(weather, height) : moonlight;
    out.light = tone([&](std::size_t at) { return clear[at] * thin; });
    const Tone noDusk{};
    const Tone zenith = skyTone(kDayZenith, kNightZenith, noDusk, weather, height);
    const Tone horizon = skyTone(kDayHorizon, kNightHorizon, kDuskHorizon, weather, height);
    const float overcast = weather.clouds * 0.85F;
    const auto gray = [&](const Tone& color) {
        const float level = brightness(color) * mix(1, 0.6F, weather.clouds);
        return mix(color, {level, level, level}, overcast);
    };
    out.zenith = gray(zenith);
    out.horizon = gray(horizon);
    const float shade = std::clamp(weather.shade, 0.5F, 3.0F);
    out.above = tone([&](std::size_t at) {
        return mix(out.zenith[at], out.horizon[at], 0.45F) * shade;
    });
    out.below = tone([&](std::size_t at) {
        return kGroundShare * (out.light[at] * std::fmax(out.toLight.y, 0.0F) / kPi) +
               0.35F * out.above[at];
    });
    out.clouds = weather.clouds;
    out.stars = 1 - ramp(height, -0.2F, 0);
    out.fog = weather.fog + 0.00002F * weather.haze;
    out.fogHeight = weather.fogHeight;
    out.fogFade = std::fmax(weather.fogFade, 1.0F);
    out.rain = weather.rain;
    out.hour = weather.hour;
    const float usual = kGroundShare * (brightness(out.light) * out.toLight.y / kPi +
                                        brightness(out.above)) +
                        kSkyShare * brightness(out.horizon);
    out.exposure = kMiddleGray / (usual + kDarkest);
    return out;
}

}  // namespace stageforge
