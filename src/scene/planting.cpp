#include "scene/planting.hpp"

#include <algorithm>
#include <cmath>
#include <random>

#include "scene/level.hpp"
#include "scene/plants.hpp"
#include "stagekit/stage/nature.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;
namespace nature = stagekit::nature;

constexpr float kEdge = 200;
constexpr float kLeastClear = 350;
constexpr float kMinFlatness = 0.85F;
constexpr float kPatchSize = 1800;
constexpr float kSmallest = 0.85F;
constexpr float kLargest = 1.2F;

std::vector<Vec3> obstaclesOn(const Scene& scene, const stagekit::Matrix& inside) {
    std::vector<Vec3> out;
    for (const auto& [id, object] : scene.objects()) {
        if (!object.land && !object.isFixed() && !isPlant(object)) {
            out.push_back(inside.point(object.position));
        }
    }
    return out;
}

float groundShare(const level::LandPoint& point, const std::vector<level::Paint>& grounds) {
    float out = 0;
    for (const level::Paint paint : grounds) {
        out += point.shares[static_cast<std::size_t>(paint)];
    }
    return out;
}

}  // namespace

std::vector<stagekit::Placement> plantSpots(const Scene& scene, const Planting& planting) {
    std::vector<stagekit::Placement> out;
    const float clear = std::max(kLeastClear, planting.spacing / 2);
    std::uint32_t seed = planting.seed;
    for (const auto& [id, object] : scene.objects()) {
        if (!object.land) {
            continue;
        }
        const Land& land = *object.land;
        const stagekit::Matrix place = object.placement().matrix();
        const std::vector<Vec3> obstacles = obstaclesOn(scene, place.inverse());
        ++seed;
        const auto density = [&](float x, float z) {
            const auto isNear = [&](const Vec3& other) {
                return std::hypot(other.x - x, other.z - z) < clear;
            };
            if (land.flatnessNear(x, z) < kMinFlatness || std::ranges::any_of(obstacles, isNear)) {
                return 0.0F;
            }
            const float patch = nature::fractalNoise(x / kPatchSize, z / kPatchSize, 2, seed);
            return groundShare(land.nearest(x, z), planting.grounds) *
                   nature::smoothstep(-0.4F, 0.3F, patch);
        };
        constexpr float kReach = Land::kHalfSize - kEdge;
        for (const nature::Spot& spot :
             nature::scatter({-kReach, -kReach, kReach, kReach}, planting.spacing, density, seed)) {
            const float size = nature::mix(kSmallest, kLargest, spot.random);
            out.push_back({place.point({spot.x, land.height(spot.x, spot.z).value_or(0), spot.z}),
                           {0, spot.yaw, 0},
                           {size, size, size}});
        }
    }
    std::ranges::shuffle(out, std::mt19937(planting.seed));
    out.resize(std::min(out.size(), planting.most));
    return out;
}

}  // namespace stageforge
