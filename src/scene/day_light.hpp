#pragma once

#include <span>

#include "scene/leaf_light.hpp"
#include "stagekit/plugin/weather.hpp"
#include "utility/float4.hpp"

namespace stageforge {

class AirTables;

inline constexpr float kMiddleGray = 0.13F;

struct SideLight {
    stagekit::Tone around{};
    float toward = 0;
};

struct DayLight {
    stagekit::Vec3 toSun;
    stagekit::Vec3 toLight;
    stagekit::Tone light{};
    stagekit::Tone skyTint{1, 1, 1};
    stagekit::Tone zenith{};
    stagekit::Tone horizon{};
    stagekit::Tone above{};
    stagekit::Tone below{};
    float clouds = 0;
    float stars = 0;
    float skyLux = 0;
    std::optional<stagekit::AirNear> nearAir;
    float fog = 0;
    float fogHeight = 0;
    float fogFade = 1;
    float rain = 0;
    float hour = 0;
    float exposure = 1;
    float bloom = 0;
};

[[nodiscard]] stagekit::WeatherHour weatherAt(const stagekit::Weather& weather, float hour);
[[nodiscard]] DayLight dayLight(const stagekit::WeatherHour& weather,
                                std::span<const stagekit::SkyLight> path = {},
                                const AirTables* air = nullptr);
[[nodiscard]] stagekit::Tone skyAt(const DayLight& day, const AirTables& air,
                                   const stagekit::Vec3& direction);
struct AirLight {
    stagekit::Tone sun{};
    stagekit::Tone again{};
};
[[nodiscard]] AirLight airLight(const DayLight& day, const AirTables& air, float height);
[[nodiscard]] DayLight clearNoon();
[[nodiscard]] SideLight sideLight(const stagekit::Vec3& normal, const DayLight& day);
[[nodiscard]] stagekit::Tone lightFrom(const SideLight& side, const DayLight& day,
                                       const LeafLight& leaf = {});
[[nodiscard]] stagekit::Tone lightOn(const stagekit::Vec3& normal, const DayLight& day);
[[nodiscard]] stagekit::Tone shownColor(const stagekit::Tone& seen, const DayLight& day);

}  // namespace stageforge
