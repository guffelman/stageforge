#include "scene/landscape.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "stagekit/stage/noise.hpp"

namespace stageforge {
namespace {

using stagekit::nature::fractalNoise;
using stagekit::nature::smoothstep;

struct Terrain {
    float height;
    float size;
    bool ridges;
    Paint ground;
    Paint patches;
    Paint slopes;
    Paint peaks;
};

constexpr std::array<Terrain, kLandformNames.size()> kTerrains{{
    {250, 5200, false, Paint::Grass, Paint::Dirt, Paint::Dirt, Paint::Grass},
    {900, 4200, false, Paint::Grass, Paint::Dirt, Paint::Rock, Paint::Grass},
    {2800, 5200, true, Paint::Grass, Paint::Dirt, Paint::Rock, Paint::Snow},
    {600, 3000, true, Paint::Sand, Paint::Sand, Paint::Sand, Paint::Sand},
    {700, 4200, false, Paint::Snow, Paint::Snow, Paint::Rock, Paint::Snow},
}};
constexpr int kOctaves = 4;
constexpr float kLevelRadius = 700;
constexpr float kLevelFade = 2600;
constexpr float kCliffHeight = 1900;
constexpr float kCliffWidth = 1500;
constexpr float kCliffFoot = 700;
constexpr float kCliffWave = 500;
constexpr float kPatchSize = 1400;
constexpr float kPatchStrength = 0.8F;

float shapeAt(const Terrain& terrain, float x, float z, std::uint32_t seed) {
    const float noise = fractalNoise(x / terrain.size, z / terrain.size, kOctaves, seed);
    if (!terrain.ridges) {
        return noise;
    }
    const float ridge = 1 - std::abs(noise);
    return ridge * ridge * ridge;
}

float fromEdge(const stagekit::Vec3& at, const OpenSides& open) {
    float nearest = std::numeric_limits<float>::max();
    const auto look = [&](bool isOpen, float distance) {
        if (!isOpen) {
            nearest = std::min(nearest, distance);
        }
    };
    look(open.left, Land::kHalfSize + at.x);
    look(open.right, Land::kHalfSize - at.x);
    look(open.back, Land::kHalfSize + at.z);
    look(open.front, Land::kHalfSize - at.z);
    return nearest;
}

float cliffAt(const stagekit::Vec3& at, float x, float z, const OpenSides& open,
              std::uint32_t seed) {
    const float wave = fractalNoise(x / kCliffWidth, z / kCliffWidth, kOctaves, seed + 7);
    const float foot = kCliffWidth + wave * kCliffWave;
    const float rise = 1 - smoothstep(foot - kCliffFoot, foot, fromEdge(at, open));
    return rise * (kCliffHeight + wave * kCliffWave);
}

PaintShares paintsAt(const Terrain& terrain, float height, float flatness, float patch) {
    PaintShares out{};
    addPaint(out, terrain.ground, 1);
    addPaint(out, terrain.patches, smoothstep(0.25F, 0.5F, patch) * kPatchStrength);
    addPaint(out, terrain.peaks, smoothstep(0.55F, 0.7F, height / terrain.height));
    addPaint(out, terrain.slopes, 1 - smoothstep(0.7F, 0.85F, flatness));
    return out;
}

}  // namespace

Land makeLand(const Landscape& landscape, const stagekit::Vec3& center, const OpenSides& open) {
    const Terrain& terrain = kTerrains[static_cast<std::size_t>(landscape.form)];
    Land out;
    for (int index = 0; index < Land::kPoints * Land::kPoints; ++index) {
        const stagekit::Vec3 at = out.position(index % Land::kPoints, index / Land::kPoints);
        const float x = center.x + at.x;
        const float z = center.z + at.z;
        const float away = smoothstep(kLevelRadius, kLevelFade, std::hypot(at.x, at.z));
        float& height = out.points()[static_cast<std::size_t>(index)].height;
        height = shapeAt(terrain, x, z, landscape.seed) * terrain.height * landscape.height * away;
        if (landscape.cliffs) {
            height += cliffAt(at, x, z, open, landscape.seed);
        }
    }
    for (int index = 0; index < Land::kPoints * Land::kPoints; ++index) {
        const int column = index % Land::kPoints;
        const int row = index / Land::kPoints;
        const stagekit::Vec3 at = out.position(column, row);
        const float patch = fractalNoise((center.x + at.x) / kPatchSize,
                                         (center.z + at.z) / kPatchSize, 2, landscape.seed + 3);
        out.points()[static_cast<std::size_t>(index)].shares =
            paintsAt(terrain, at.y, out.flatness(column, row), patch);
    }
    return out;
}

}  // namespace stageforge
