#include "scene/day_light.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "scene/air_tables.hpp"

namespace stageforge {
namespace {

using stagekit::Tone;
using stagekit::Vec3;
using stagekit::WeatherHour;

constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kDay = 24;
constexpr float kNoon = 12;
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
constexpr float kDarkest = 0.75F;
constexpr float kEyeHeight = 2;
constexpr float kSunEdge = 0.01F;
constexpr float kLowSky = 0.02F;
constexpr int kSkyRings = 6;
constexpr int kSkyTurns = 8;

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

struct Heavens {
    Vec3 toSun;
    Vec3 toMoon;
    bool isDay = false;
};

Heavens usualHeavens(float hour) {
    if (hour >= kSunrise && hour < kSunset) {
        const Vec3 sun = onPath((hour - kSunrise) / (kSunset - kSunrise));
        return {sun, onPath(sinceSunset(hour) / (kDay - kSunset + kSunrise)), true};
    }
    const Vec3 moon = onPath(sinceSunset(hour) / (kDay - kSunset + kSunrise));
    return {moon * -1.0F, moon, false};
}

template <typename Entry>
struct Neighbours {
    const Entry& before;
    const Entry& after;
    float share = 0;
};

template <typename Entry>
Neighbours<Entry> around(std::span<const Entry> hours, float hour) {
    const auto next = std::ranges::upper_bound(hours, hour, {}, &Entry::hour);
    const Entry& after = next == hours.end() ? hours.front() : *next;
    const Entry& before = next == hours.begin() ? hours.back() : *std::prev(next);
    const float span = std::fmod(after.hour - before.hour + kDay, kDay);
    const float passed = std::fmod(hour - before.hour + kDay, kDay);
    return {before, after, span > 0 ? passed / span : 0};
}

Heavens heavensAt(std::span<const stagekit::SkyLight> path, float hour) {
    if (path.empty()) {
        return usualHeavens(hour);
    }
    const Neighbours<stagekit::SkyLight> near = around(path, hour);
    const auto between = [&](const Vec3& a, const Vec3& b) {
        return stagekit::normalized(stagekit::normalized(a) * (1 - near.share) +
                                    stagekit::normalized(b) * near.share);
    };
    const Vec3 sun = between(near.before.toSun, near.after.toSun);
    return {sun, between(near.before.toMoon, near.after.toMoon), sun.y > 0};
}

std::optional<float> mix(const std::optional<float>& a, const std::optional<float>& b,
                         float share) {
    return a && b ? std::optional(mix(*a, *b, share)) : std::nullopt;
}

std::optional<stagekit::AirNear> mix(const std::optional<stagekit::AirNear>& a,
                                     const std::optional<stagekit::AirNear>& b, float share) {
    if (!a || !b) {
        return std::nullopt;
    }
    return stagekit::AirNear{.low = mix(a->low, b->low, share),
                             .over = mix(a->over, b->over, share),
                             .far = mix(a->far, b->far, share),
                             .bend = mix(a->bend, b->bend, share)};
}

float sunLuxOf(const WeatherHour& weather) {
    return weather.sunLux.value_or(kSunLux * weather.light);
}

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
            .rain = mix(a.rain, b.rain, share),
            .bloom = mix(a.bloom, b.bloom, share),
            .sunLux = mix(a.sunLux, b.sunLux, share),
            .moonLux = mix(a.moonLux, b.moonLux, share),
            .airNear = mix(a.airNear, b.airNear, share)};
}

Tone sunlight(const WeatherHour& weather, float height) {
    const float air = (0.7F + 0.3F * std::min(weather.haze, 3.0F)) / (height + 0.06F);
    const float amount = sunLuxOf(weather) * ramp(height, 0, 0.08F);
    return tone(
        [&](std::size_t at) { return amount * weather.lightTint[at] * std::exp(-kAir[at] * air); });
}

Tone skyTone(const Tone& day, const Tone& night, const Tone& dusk, const WeatherHour& weather,
             float height) {
    const float daylight = ramp(height, -0.12F, 0.5F);
    const float evening = ramp(height, -0.16F, 0.02F) * (1 - ramp(height, 0.02F, 0.35F));
    return tone([&](std::size_t at) {
        return (day[at] * daylight + dusk[at] * evening) * weather.skyTint[at] + night[at];
    });
}

Tone grayed(const Tone& color, float clouds) {
    const float level = brightness(color) * mix(1, 0.6F, clouds);
    return mix(color, {level, level, level}, clouds * 0.85F);
}

Tone meanSky(const DayLight& day, const AirTables& air) {
    Tone sum{};
    for (int at = 0; at < kSkyRings * kSkyTurns; ++at) {
        const float rise = std::sqrt((static_cast<float>(at / kSkyTurns) + 0.5F) / kSkyRings);
        const float turn = (static_cast<float>(at % kSkyTurns) + 0.5F) * 2 * kPi / kSkyTurns;
        const float flat = std::sqrt(1 - rise * rise);
        const Tone seen = skyAt(day, air, {flat * std::cos(turn), rise, flat * std::sin(turn)});
        sum = tone([&](std::size_t c) { return sum[c] + seen[c]; });
    }
    return tone([&](std::size_t c) { return sum[c] / (kSkyRings * kSkyTurns); });
}

float toneCurve(float light) {
    const float bent = std::clamp(
        light * (2.51F * light + 0.03F) / (light * (2.43F * light + 0.59F) + 0.14F), 0.0F, 1.0F);
    return bent < 0.0031308F ? 12.92F * bent : 1.055F * std::pow(bent, 1 / 2.4F) - 0.055F;
}
}  // namespace

WeatherHour weatherAt(const stagekit::Weather& weather, float hour) {
    const auto [before, after, share] = around(std::span(weather.hours), hour);
    return mix(before, after, hour, share);
}

DayLight dayLight(const WeatherHour& weather, std::span<const stagekit::SkyLight> path,
                  const AirTables* air) {
    const Heavens heavens = heavensAt(path, weather.hour);
    const bool isDay = heavens.isDay;
    const Vec3& moon = heavens.toMoon;
    DayLight out;
    out.toSun = heavens.toSun;
    out.toLight = isDay ? heavens.toSun : moon;
    const float height = out.toSun.y;
    const float thin = 1 - 0.94F * weather.clouds * weather.clouds;
    const float moonLux = weather.moonLux.value_or(kMoonLux * weather.light);
    const Tone moonlight = tone([&](std::size_t at) {
        return moonLux * weather.lightTint[at] * kMoonTint[at] * ramp(moon.y, 0, 0.15F);
    });
    const auto throughAir = [&] {
        const Tone left = air->lightLeft(kEyeHeight, height);
        const float amount = sunLuxOf(weather) * ramp(height, 0, kSunEdge);
        return tone([&](std::size_t at) { return amount * weather.lightTint[at] * left[at]; });
    };
    const Tone sun = air != nullptr ? throughAir() : sunlight(weather, height);
    const Tone clear = isDay ? sun : moonlight;
    out.light = tone([&](std::size_t at) { return clear[at] * thin; });
    const Tone noDusk{};
    const Tone zenith = skyTone(kDayZenith, kNightZenith, noDusk, weather, height);
    const Tone horizon = skyTone(kDayHorizon, kNightHorizon, kDuskHorizon, weather, height);
    out.zenith = grayed(zenith, weather.clouds);
    out.horizon = grayed(horizon, weather.clouds);
    out.skyTint = weather.skyTint;
    out.clouds = weather.clouds;
    out.skyLux = weather.sunLux.value_or(kSunLux);
    const float shade = std::clamp(weather.shade, 0.5F, 3.0F);
    Tone around = mix(out.zenith, out.horizon, 0.45F);
    if (air != nullptr) {
        out.zenith = skyAt(out, *air, {0, 1, 0});
        out.horizon = skyAt(out, *air, stagekit::normalized({out.toSun.z, kLowSky, -out.toSun.x}));
        around = meanSky(out, *air);
    }
    out.above = tone([&](std::size_t at) { return around[at] * shade; });
    const float returned = air != nullptr ? kGroundShare : 0.35F;
    out.below = tone([&](std::size_t at) {
        return kGroundShare * (out.light[at] * std::fmax(out.toLight.y, 0.0F) / kPi) +
               returned * out.above[at];
    });
    out.stars = 1 - ramp(height, -0.2F, 0);
    if (air != nullptr) {
        out.nearAir = weather.airNear;
    }
    out.fog = weather.fog + (out.nearAir ? 0 : 0.00002F * weather.haze);
    out.fogHeight = weather.fogHeight;
    out.fogFade = std::fmax(weather.fogFade, 1.0F);
    out.rain = weather.rain;
    out.hour = weather.hour;
    out.bloom = std::clamp(weather.bloom, 0.0F, 1.0F);
    const float usual =
        kGroundShare * (brightness(out.light) * out.toLight.y / kPi + brightness(out.above)) +
        kSkyShare * brightness(out.horizon);
    out.exposure = kMiddleGray / (usual + kDarkest);
    return out;
}

Tone skyAt(const DayLight& day, const AirTables& air, const Vec3& direction) {
    const Tone lit = air.sky(direction, day.toSun);
    const Tone night =
        mix(kNightZenith, kNightHorizon, std::pow(1 - std::clamp(direction.y, 0.0F, 1.0F), 4.0F));
    return grayed(
        tone([&](std::size_t at) { return day.skyLux * day.skyTint[at] * lit[at] + night[at]; }),
        day.clouds);
}

AirLight airLight(const DayLight& day, const AirTables& air, float height) {
    const auto lit = [&](const Tone& share) {
        return grayed(
            tone([&](std::size_t at) { return day.skyLux * day.skyTint[at] * share[at]; }),
            day.clouds);
    };
    return {lit(air.lightLeft(height, day.toSun.y)), lit(air.again(height, day.toSun.y))};
}

DayLight clearNoon() { return dayLight({.hour = kNoon}); }

SideLight sideLight(const Vec3& normal, const DayLight& day) {
    const float upward = normal.y * 0.5F + 0.5F;
    return {tone([&](std::size_t at) { return mix(day.below[at], day.above[at], upward); }),
            stagekit::dot(normal, day.toLight)};
}

Tone lightFrom(const SideLight& side, const DayLight& day, const LeafLight& leaf) {
    const float facing =
        leaf.front * std::fmax(side.toward, 0.0F) + leaf.through * std::fmax(-side.toward, 0.0F);
    return tone([&](std::size_t at) { return side.around[at] + day.light[at] * facing / kPi; });
}

Tone lightOn(const Vec3& normal, const DayLight& day) {
    return lightFrom(sideLight(normal, day), day);
}

Tone shownColor(const Tone& seen, const DayLight& day) {
    return tone([&](std::size_t at) { return toneCurve(seen[at] * day.exposure); });
}
}  // namespace stageforge
