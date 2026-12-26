#pragma once

#include <array>
#include <map>
#include <optional>
#include <set>
#include <vector>

#include "scene/level.hpp"
#include "scene/wind.hpp"
#include "stagekit/stage/daylight.hpp"
#include "utility/float4.hpp"

namespace stageforge {

struct SkyColors {
    Float4 dome{};
    Float4 cloudTop{};
    Float4 cloudBase{};
    Float4 cloudShade{};
    Float4 outerHaze{};
    Float4 innerHaze{};
    bool visible = false;
};

struct Palette {
    Float4 actor{};
    std::array<Float4, 4> ground{};
    std::array<Float4, 6> lamps{};
    Float4 fogColor{};
    float fogStart = 0;
    float fogEnd = 0;
    float groundLight = 1;
    float cloudShadow = 0;
    SkyColors sky;
};

struct RoomSettings {
    Wind wind;
    float seaLevel = 0;
    float grassLight = 1;
};

struct RoomLamp {
    stagekit::Vec3 position;
    float radius = 0;
    std::array<float, 2> direction{};
    float cone = 0;
    std::uint8_t coneShape = 0;
    std::uint8_t falloff = 0;
    std::optional<Float4> color;
};

struct LayerPalettes {
    std::vector<Palette> palettes;
    std::vector<std::array<std::uint8_t, 8>> times;
    std::vector<std::uint8_t> rooms;
};

struct Environment {
    std::map<char, LayerPalettes> layers;
    std::vector<char> roomLayers;
    std::map<unsigned, std::vector<RoomLamp>> lamps;
    std::map<unsigned, RoomSettings> settings;
    std::set<unsigned> outdoor;
};

[[nodiscard]] std::vector<RoomLamp> roomLamps(const std::vector<stagekit::Lamp>& lamps);
[[nodiscard]] Environment readEnvironment(const Scene& scene, unsigned layer);
[[nodiscard]] Environment readEnvironment(const stagekit::Daylight& light);

}  // namespace stageforge
