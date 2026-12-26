#pragma once

#include <array>
#include <utility>
#include <vector>

#include "scene/environment.hpp"
#include "stagekit/stage/baked_light.hpp"

namespace stageforge {

struct Lamp {
    Float4 position{};
    Float4 color{};
    Float4 direction{};
    Float4 cone{1, 0, 0, 0};
    Float4 falloff{1, 0, 0, 0};
};

struct LightState {
    std::array<Float4, 4> ground{};
    Float4 actor{};
    Float4 fogColor{};
    float fogStart = 0;
    float fogEnd = 0;
    float cloudShadow = 0;
    float unused = 0;
    Float4 shine{};
    std::array<Lamp, 8> lamps{};
};
static_assert(sizeof(LightState) == 768);

struct Sun {
    stagekit::Vec3 toward{0, 1, 0};
    Float4 core{};
    Float4 glow{};
    float strength = 0;
    float low = 0;
    float set = 0;
};

struct RoomLight {
    LightState ground;
    LightState actors;
    LightState grass;
    LightState scenery;
    LightState baked;
    SkyColors sky;
    Sun sun;
    Wind wind;
    float seaLevel = 0;

    void clearFog();
};

inline constexpr float kNoon = 12;

[[nodiscard]] std::size_t timeOfDay(float hour);

struct LampShares {
    float actors = 1;
    float ground = 1;
    stagekit::LiveLight live;
};

class Lighting {
public:
    Lighting() = default;
    explicit Lighting(const Scene& scene, unsigned layer = 0)
        : environment_(readEnvironment(scene, layer)) {}
    explicit Lighting(const stagekit::Daylight& light) : environment_(readEnvironment(light)) {}

    void setLamps(std::vector<stagekit::Lamp> lamps, LampShares shares) {
        ownLamps_ = std::move(lamps);
        shares_ = shares;
    }
    [[nodiscard]] RoomLight at(unsigned room, float hour, const stagekit::Vec3& eye) const;

private:
    [[nodiscard]] const Palette& palette(unsigned room, std::size_t time) const;
    [[nodiscard]] Palette paletteAt(unsigned room, float daytime) const;
    [[nodiscard]] std::array<Lamp, 8> lampsAt(unsigned room, float daytime, const Palette& palette,
                                              const stagekit::Vec3& eye) const;

    Environment environment_;
    std::vector<stagekit::Lamp> ownLamps_;
    LampShares shares_;
};

}  // namespace stageforge
