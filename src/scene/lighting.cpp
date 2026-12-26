#include "scene/lighting.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

#include "courage/stage/daylight.hpp"
#include "stagekit/framework/start_place.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kFar = 0.99999F;
constexpr std::size_t kFirstRoomLamp = 2;
constexpr float kSunRadius = 10000;
constexpr float kSunDistance = 80000;

struct Span {
    float from;
    float to;
    std::size_t first;
    std::size_t last;
};

constexpr std::array<Span, 10> kDaySchedule{{{0, 75, 5, 5},
                                             {75, 90, 5, 0},
                                             {90, 105, 0, 1},
                                             {105, 135, 1, 2},
                                             {135, 240, 2, 2},
                                             {240, 255, 2, 3},
                                             {255, 270, 3, 3},
                                             {270, 285, 3, 4},
                                             {285, 300, 4, 5},
                                             {300, 361, 5, 5}}};

const Span& spanAt(float daytime) {
    return *std::ranges::find_if(kDaySchedule, [&](const Span& each) { return daytime < each.to; });
}

float radians(float degrees) { return degrees * std::numbers::pi_v<float> / 180; }

float lerp(float a, float b, float t) { return a + (b - a) * t; }

Float4 lerp(const Float4& a, const Float4& b, float t) {
    Float4 out{};
    for (std::size_t part = 0; part < out.size(); ++part) {
        out[part] = lerp(a[part], b[part], t);
    }
    return out;
}

Float4 scaled(const Float4& color, float amount) {
    return {color[0] * amount, color[1] * amount, color[2] * amount, color[3]};
}

SkyColors lerp(const SkyColors& a, const SkyColors& b, float t) {
    return {lerp(a.dome, b.dome, t),
            lerp(a.cloudTop, b.cloudTop, t),
            lerp(a.cloudBase, b.cloudBase, t),
            lerp(a.cloudShade, b.cloudShade, t),
            lerp(a.outerHaze, b.outerHaze, t),
            lerp(a.innerHaze, b.innerHaze, t),
            a.visible || b.visible};
}

Palette lerp(const Palette& a, const Palette& b, float t) {
    Palette out;
    out.actor = lerp(a.actor, b.actor, t);
    for (std::size_t index = 0; index < out.ground.size(); ++index) {
        out.ground[index] = lerp(a.ground[index], b.ground[index], t);
    }
    for (std::size_t index = 0; index < out.lamps.size(); ++index) {
        out.lamps[index] = lerp(a.lamps[index], b.lamps[index], t);
    }
    out.fogColor = lerp(a.fogColor, b.fogColor, t);
    out.fogStart = lerp(a.fogStart, b.fogStart, t);
    out.fogEnd = lerp(a.fogEnd, b.fogEnd, t);
    out.groundLight = lerp(a.groundLight, b.groundLight, t);
    out.cloudShadow = lerp(a.cloudShadow, b.cloudShadow, t);
    out.sky = lerp(a.sky, b.sky, t);
    return out;
}

float ramp(float value, float from, float to) {
    return std::clamp((value - from) / (to - from), 0.0F, 1.0F);
}

Sun sunAt(float daytime, const Vec3& toward) {
    constexpr Float4 kCore{1, 1, 253.0F / 255, 1};
    constexpr Float4 kHighGlow{156.0F / 255, 121.0F / 255, 92.0F / 255, 1};
    constexpr Float4 kDawnGlow{1, 110.0F / 255, 43.0F / 255, 1};
    constexpr Float4 kDuskGlow{1, 78.0F / 255, 0, 1};
    constexpr float kFade = 3;
    const bool morning = daytime < 180;
    const float high = morning ? ramp(daytime, 90, 105) : 1 - ramp(daytime, 247.5F, 270);
    Sun out;
    out.toward = toward;
    out.core = lerp(kCore, {1, 1, 1, 1}, high);
    out.glow = lerp(morning ? kDawnGlow : kDuskGlow, kHighGlow, high);
    out.strength = ramp(daytime, 77.5F, 77.5F + kFade) * (1 - ramp(daytime, 285 - kFade, 285));
    out.low = std::fmax(1 - ramp(daytime, 97.5F - kFade, 97.5F), ramp(daytime, 255, 255 + kFade));
    out.set = daytime < 255 ? 0 : ramp(daytime, 240, 270);
    return out;
}

float grassShine(float daytime) {
    constexpr std::array<std::array<float, 2>, 5> kSteps{
        {{90, 100}, {135, 82}, {225, 57}, {270, 82}, {315, 100}}};
    for (std::size_t step = 1; step < kSteps.size(); ++step) {
        const auto [from, first] = kSteps[step - 1];
        const auto [to, last] = kSteps[step];
        if (daytime >= from && daytime < to) {
            return lerp(first, last, ramp(daytime, from, to)) / 255;
        }
    }
    return 100.0F / 255;
}

Float4 toPoint(const Vec3& v) { return {v.x, v.y, v.z, 1}; }

Float4 spotAttenuation(float degrees, std::uint8_t shape) {
    if (degrees <= 0 || degrees > 90) {
        return {1, 0, 0, 0};
    }
    const float edge = std::cos(radians(degrees));
    const float rest = 1 - edge;
    const float square = rest * rest;
    switch (shape) {
        case 1: return {edge * -1000, 1000, 0, 0};
        case 2: return {-edge / rest, 1 / rest, 0, 0};
        case 3: return {0, -edge / rest, 1 / rest, 0};
        case 4: return {edge * (edge - 2) / square, 2 / square, -1 / square, 0};
        case 5: return {edge * -4 / square, (edge + 1) * 4 / square, -4 / square, 0};
        case 6: return {1 - 2 * edge * edge / square, edge * 4 / square, -2 / square, 0};
        default: return {1, 0, 0, 0};
    }
}

Float4 distanceAttenuation(float radius, std::uint8_t shape) {
    const float reach = std::fmax(radius, 0.000001F);
    const float lost = (1 - kFar) / kFar;
    switch (shape) {
        case 1: return {1, lost / reach, 0, 0};
        case 2: return {1, lost * 0.5F / reach, lost * 0.5F / (reach * reach), 0};
        case 3: return {1, 0, lost / (reach * reach), 0};
        default: return {1, 0, 0, 0};
    }
}

float orbitAngle(float daytime) {
    if (daytime >= 90 && daytime <= 270) {
        return (daytime - 90) / 180 * 150 + 105;
    }
    const float night = daytime < 90 ? daytime + 360 : daytime;
    return (night - 270) / 180 * 210 + 255;
}

Vec3 orbitPoint(float daytime) {
    const float angle = radians(orbitAngle(daytime));
    return {std::sin(angle) * kSunDistance, -std::cos(angle) * kSunDistance,
            std::cos(angle) * -48000};
}

Lamp makeLamp(const RoomLamp& lamp) {
    const float x = radians(lamp.direction[0]);
    const float y = radians(lamp.direction[1]);
    Lamp out;
    out.position = toPoint(lamp.position);
    out.direction = {-std::cos(x) * std::cos(y), -std::sin(x), -std::cos(x) * std::sin(y), 0};
    out.cone = spotAttenuation(lamp.cone, lamp.coneShape);
    out.falloff = distanceAttenuation(lamp.radius, lamp.falloff);
    return out;
}

Palette defaultPalette() {
    Palette out;
    out.actor = {0.38F, 0.40F, 0.44F, 1};
    out.ground.fill({0.45F, 0.47F, 0.50F, 1});
    out.lamps[0] = {0.62F, 0.60F, 0.54F, 1};
    out.lamps[1] = {0.10F, 0.12F, 0.16F, 1};
    out.fogColor = {0.46F, 0.59F, 0.70F, 1};
    out.fogStart = 30000;
    out.fogEnd = 200000;
    out.sky.dome = {0.30F, 0.47F, 0.66F, 1};
    return out;
}

}  // namespace

void RoomLight::clearFog() {
    for (LightState* light : {&ground, &actors, &grass, &scenery, &baked}) {
        light->fogStart = std::numeric_limits<float>::max();
        light->fogEnd = std::numeric_limits<float>::max();
    }
}

const Palette& Lighting::palette(unsigned room, std::size_t time) const {
    static const Palette kDefault = defaultPalette();
    const auto& roomLayers = environment_.roomLayers;
    const auto found = environment_.layers.find(room < roomLayers.size() ? roomLayers[room] : '0');
    if (found == environment_.layers.end() || found->second.rooms.empty()) {
        return kDefault;
    }
    const auto& [palettes, times, rooms] = found->second;
    const std::size_t row = rooms[room < rooms.size() ? room : 0];
    if (row >= times.size()) {
        return kDefault;
    }
    const std::size_t index = times[row][time];
    return index < palettes.size() ? palettes[index] : kDefault;
}

Palette Lighting::paletteAt(unsigned room, float daytime) const {
    const Span& span = spanAt(daytime);
    return lerp(palette(room, span.first), palette(room, span.last),
                (daytime - span.from) / (span.to - span.from));
}

std::size_t timeOfDay(float hour) {
    const float daytime = hour * stagekit::kDegreesPerHour;
    const Span& span = spanAt(daytime);
    return daytime < (span.from + span.to) / 2 ? span.first : span.last;
}

std::array<Lamp, 8> Lighting::lampsAt(unsigned room, float daytime, const Palette& palette,
                                      const Vec3& eye) const {
    const auto found = environment_.lamps.find(room);
    const std::vector<RoomLamp> placed =
        ownLamps_.empty() && found != environment_.lamps.end()
            ? found->second
            : roomLamps(stagekit::nearestLamps(ownLamps_, eye,
                                               stagekit::kMostLamps - stagekit::kSkyLamps));
    const bool outdoor = environment_.outdoor.contains(room) || environment_.layers.empty();
    std::array<Lamp, 8> out{};
    for (std::size_t slot = 0; slot < palette.lamps.size(); ++slot) {
        Lamp& lamp = out[slot + kFirstRoomLamp];
        if (slot < 2 && outdoor) {
            const float time = slot == 0 ? daytime : std::fmod(daytime + 180, 360.0F);
            lamp.position = toPoint(eye + orbitPoint(time));
            lamp.falloff = distanceAttenuation(kSunRadius, 3);
            lamp.color = palette.lamps[slot];
        } else if (slot < placed.size()) {
            lamp = makeLamp(placed[slot]);
            lamp.color = placed[slot].color.value_or(palette.lamps[slot]);
        }
    }
    return out;
}

RoomLight Lighting::at(unsigned room, float hour, const Vec3& eye) const {
    const float daytime = std::fmod(hour * stagekit::kDegreesPerHour, 360.0F);
    const Palette palette = paletteAt(room, daytime);
    const auto found = environment_.settings.find(room);
    const RoomSettings settings =
        found != environment_.settings.end() ? found->second : RoomSettings{};
    LightState state;
    state.ground = palette.ground;
    state.actor = palette.actor;
    state.fogColor = palette.fogColor;
    state.fogStart = palette.fogStart;
    state.fogEnd = palette.fogEnd;
    state.cloudShadow = palette.cloudShadow;
    state.lamps = lampsAt(room, daytime, palette, eye);
    RoomLight out{.ground = state,
                  .actors = state,
                  .grass = state,
                  .baked = state,
                  .sky = palette.sky,
                  .sun = sunAt(daytime, stagekit::normalized(orbitPoint(daytime))),
                  .wind = settings.wind,
                  .seaLevel = settings.seaLevel};
    const stagekit::LiveLight& live = shares_.live;
    const float bakedGround = live.followsDay ? palette.groundLight : live.ground;
    for (std::size_t slot = 0; slot < state.lamps.size(); ++slot) {
        const bool isOwn = !ownLamps_.empty() && slot >= kFirstRoomLamp + stagekit::kSkyLamps;
        const float actors = isOwn ? shares_.actors : 1;
        const float ground = isOwn ? shares_.ground : 1;
        out.actors.lamps[slot].color = scaled(state.lamps[slot].color, actors);
        out.ground.lamps[slot].color =
            scaled(state.lamps[slot].color, palette.groundLight * ground);
        out.baked.lamps[slot].color = scaled(state.lamps[slot].color, bakedGround * actors);
        out.grass.lamps[slot].color = scaled(state.lamps[slot].color, settings.grassLight);
    }
    if (!live.followsDay) {
        out.baked.ground.fill({live.ambient, live.ambient, live.ambient, 1});
    }
    out.scenery = out.ground;
    out.scenery.actor = state.ground.front();
    out.grass.shine = scaled(palette.lamps[0], 0.5F + 0.5F * palette.groundLight);
    out.grass.shine[3] = grassShine(daytime);
    return out;
}

}  // namespace stageforge
