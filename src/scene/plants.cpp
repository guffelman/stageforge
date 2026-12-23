#include "scene/plants.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <span>

namespace stageforge {
namespace {

using Offset = std::array<float, 2>;

constexpr std::array<std::string_view, 6> kNames{"Grass",  "flower",  "flwr7",
                                                 "flwr17", "pflower", "pflwrx7"};
// Where the game plants each clump, by the actor's type.
constexpr std::array<Offset, 3> kThreeClumps{{{25, 25}, {25, -25}, {-25, 0}}};
constexpr std::array<Offset, 7> kSevenClumps{
    {{0, 0}, {3, -50}, {-2, 50}, {50, 27}, {52, -25}, {-50, 22}, {-50, -29}}};
constexpr std::array<Offset, 21> kManyClumps{
    {{-18, 76},   {-15, 26},  {133, 0},   {80, 23},  {86, -83},   {33, -56},  {83, -27},
     {-120, -26}, {-18, -74}, {-20, -21}, {-73, 1},  {-67, -102}, {-21, 126}, {-120, -78},
     {-70, -49},  {32, 103},  {34, 51},   {-72, 98}, {-68, 47},   {33, -5},   {135, -53}}};
constexpr std::array<Offset, 7> kLooseFlowers{
    {{-24, -28}, {27, -28}, {-21, 33}, {-18, -34}, {44, -4}, {41, 10}, {24, 39}}};
constexpr std::array<Offset, 17> kManyFlowers{{{-55, -22},
                                               {-28, -50},
                                               {-77, 11},
                                               {55, -44},
                                               {83, -71},
                                               {11, -48},
                                               {97, -34},
                                               {-74, -57},
                                               {31, 58},
                                               {59, 30},
                                               {13, 23},
                                               {-12, 54},
                                               {55, 97},
                                               {10, 92},
                                               {33, -10},
                                               {-99, -27},
                                               {40, -87}}};
constexpr std::array<Offset, 7> kTightFlowers{
    {{0, 3}, {-26, -29}, {7, -25}, {31, -5}, {-7, 40}, {-35, 15}, {23, 32}}};
constexpr float kWideSpread = 2.3F;
// The highest value of a color channel means the room's own color.
constexpr std::uint32_t kRoomColor = 31;
constexpr float kGrassRandomPoses = 15;
constexpr float kFlowerRandomPoses = 7;
constexpr std::size_t kGrassPoses = 16;
constexpr std::size_t kFlowerPoses = 8;
constexpr float kFps = 30;
constexpr float kRadiansPerUnit = std::numbers::pi_v<float> / 32768;
constexpr float kDegrees = 180 / std::numbers::pi_v<float>;
constexpr float kMinWind = 0.09F;

std::span<const Offset> clumpOffsets(std::uint32_t type) {
    switch (type) {
        case 0: return kThreeClumps;
        case 2: return kManyClumps;
        case 4: return kLooseFlowers;
        case 5: return kManyFlowers;
        case 6: return kTightFlowers;
        default: return kSevenClumps;
    }
}

// The game's own cheap random number, so every clump matches.
float pseudoRandom(float seed) {
    return static_cast<float>((static_cast<std::int32_t>(seed) * 3535) & 0xFFF) / 4096;
}

float lowByte(float value) { return static_cast<float>(static_cast<std::int32_t>(value) & 0xFF); }

std::array<float, 3> grassColor(std::uint32_t packed, const stagekit::Vec3& at, bool first) {
    const float byRoom = 1 - lowByte(at.x) / 512;
    const float byPlace = std::fmin(1.1F - lowByte(at.x) / 2000 - lowByte(at.z) / 2000, 1.0F);
    const float red = static_cast<float>(packed & 31U);
    const float loss = first ? 0 : (0.2F + 0.8F * red / 31) * 10 * pseudoRandom(at.x + at.z);
    std::array<float, 3> out{};
    for (std::size_t part = 0; part < out.size(); ++part) {
        const std::uint32_t level = packed >> (part * 5) & 31U;
        const float faded = std::fmax(static_cast<float>(level) - loss, 0.0F);
        out[part] = level == kRoomColor ? -byRoom : std::floor(faded) * 2 / 255 * byPlace;
    }
    return out;
}

std::array<float, 3> flowerColor(std::uint32_t packed) {
    std::array<float, 3> out{};
    for (std::size_t part = 0; part < out.size(); ++part) {
        const std::uint32_t level = packed >> (part * 5) & 31U;
        out[part] = level == kRoomColor ? -1 : static_cast<float>(level) * 2 / 255;
    }
    return out;
}

std::array<float, 3> tallFlowerColor(std::size_t index) {
    constexpr std::array<std::array<float, 3>, 8> kShades{{{-0.6F, -1, -1},
                                                           {-1, -0.6F, -1},
                                                           {-1, -1, -0.6F},
                                                           {-0.6F, -0.6F, -1},
                                                           {-1, -0.6F, -0.6F},
                                                           {-0.6F, -1, -0.6F},
                                                           {-0.6F, -0.6F, -0.6F},
                                                           {-0.6F, -0.6F, -0.6F}}};
    return kShades[index % kShades.size()];
}

stagekit::Vec3 grassSize(std::uint32_t variant, const stagekit::Vec3& at, std::size_t index) {
    const float random = (pseudoRandom(at.x) + pseudoRandom(at.z)) / 2;
    const float size = random * 0.3F + 0.7F;
    if (variant >= 10) {
        const float width = (random * 0.4F + 0.6F) * 2;
        return {width, size * (static_cast<float>(index & 3U) * 0.1F + 0.64F), width};
    }
    return {size, size * 0.8F - (variant >= 7 ? 0.22F : 0), size};
}

Clump grassAt(const Object& object, const stagekit::Vec3& at, std::size_t index) {
    const std::uint32_t variant = static_cast<std::uint16_t>(object.angle[0]) & 0xFFU;
    const auto color = static_cast<std::uint16_t>(object.angle[2]);
    return {variant >= 4 && variant <= 9 ? Plant::WaterGrass : Plant::Grass, at,
            grassSize(variant, at, index), grassColor(color, at, index == 0),
            static_cast<unsigned>(pseudoRandom(at.x + at.z * 3) * kGrassRandomPoses)};
}

// The game moves its sway on once for each pose, so 16 times a frame.
float grassLean(std::size_t phase, float frames, float force) {
    const float at = static_cast<float>(phase);
    const float steps = frames * kGrassPoses + at;
    const float fast = std::sin((steps * 525 * force + at * 3050) * kRadiansPerUnit);
    const float slow = std::sin(steps * 325 * force * kRadiansPerUnit);
    const float reach = (1 - 0.2F * at / kGrassPoses) * 5000 * (fast + 1.6F + 0.7F * slow);
    return 0.7F * force * (500 + reach) * kRadiansPerUnit;
}

stagekit::Matrix leanMatrix(float heading, float lean) {
    const auto rotation = [](float pitch, float yaw) {
        return stagekit::Placement{{}, {pitch * kDegrees, yaw * kDegrees, 0}}.matrix();
    };
    return rotation(0, heading) * rotation(lean, 0) * rotation(0, -heading);
}

}  // namespace

std::string plantKey(Plant plant) { return "plant " + std::to_string(static_cast<int>(plant)); }

bool isPlant(const Object& object) {
    const std::uint32_t kind = object.params >> 4U & 3U;
    return kind != 1 && std::ranges::find(kNames, object.name) != kNames.end();
}

std::vector<Clump> makeClumps(const Object& object) {
    const std::uint32_t kind = object.params >> 4U & 3U;
    const std::uint32_t variant = static_cast<std::uint16_t>(object.angle[0]) & 0xFFU;
    const bool grass = kind == 0;
    const std::uint32_t type = grass && variant >= 1 ? (variant - 1) % 3 : object.params & 0xFU;
    const float spread = grass && variant >= 10 ? kWideSpread : 1;
    std::vector<Clump> out;
    for (const auto& [x, z] : clumpOffsets(type)) {
        const stagekit::Vec3 at = object.position + stagekit::Vec3{x * spread, 0, z * spread};
        if (grass) {
            out.push_back(grassAt(object, at, out.size()));
            continue;
        }
        Clump& flower = out.emplace_back();
        flower.position = at;
        flower.phase = static_cast<unsigned>(pseudoRandom(at.x + at.z * 3) * kFlowerRandomPoses);
        if (kind == 2) {
            flower.plant = Plant::Flower;
            flower.ambient = flowerColor(static_cast<std::uint16_t>(object.angle[2]));
        } else {
            flower.plant = Plant::TallFlower;
            flower.ambient = tallFlowerColor(out.size() - 1);
        }
    }
    return out;
}

std::vector<stagekit::Matrix> swayPoses(Plant plant, float seconds, const Wind& wind) {
    const float frames = seconds * kFps;
    std::vector<stagekit::Matrix> out;
    if (plant == Plant::Flower || plant == Plant::TallFlower) {
        for (std::size_t phase = 0; phase < kFlowerPoses; ++phase) {
            const float at = static_cast<float>(phase);
            const float lean = 1000 + 100 * std::cos(1000 * (frames + at * 250) * kRadiansPerUnit);
            out.push_back(leanMatrix(at * 0x2000 * kRadiansPerUnit, lean * kRadiansPerUnit));
        }
        return out;
    }
    const float force = std::fmax(wind.strength * wind.strength, kMinWind);
    for (std::size_t phase = 0; phase < kGrassPoses; ++phase) {
        out.push_back(leanMatrix(wind.heading, grassLean(phase, frames, force)));
    }
    return out;
}

}  // namespace stageforge
