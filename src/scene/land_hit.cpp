#include "scene/land_hit.hpp"

#include "scene/hit.hpp"

namespace stageforge {

std::optional<float> hitLand(const stagekit::level::Land& land, const Ray& ray) {
    constexpr int kCells = stagekit::level::Land::kCells;
    std::optional<float> nearest;
    for (int cell = 0; cell < kCells * kCells; ++cell) {
        const int column = cell % kCells;
        const int row = cell / kCells;
        const stagekit::Vec3 start = land.position(column, row);
        const stagekit::Vec3 end = land.position(column + 1, row + 1);
        nearest = nearer(nearest, hitTriangle(ray, {start, land.position(column, row + 1), end}));
        nearest = nearer(nearest, hitTriangle(ray, {start, end, land.position(column + 1, row)}));
    }
    return nearest;
}

}  // namespace stageforge
