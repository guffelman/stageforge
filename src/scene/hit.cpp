#include "scene/hit.hpp"

#include <cmath>
#include <limits>
#include <numbers>

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kParallel = 1e-4F;

}  // namespace

Vec3 rotateY(const Vec3& v, float degrees) {
    const float angle = degrees * std::numbers::pi_v<float> / 180;
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    return {v.x * c + v.z * s, v.y, v.z * c - v.x * s};
}

std::optional<float> hitBox(const Ray& ray, const Vec3& center, const Vec3& half,
                            float yawDegrees) {
    const Vec3 origin = rotateY(ray.origin - center, -yawDegrees);
    const Vec3 direction = rotateY(ray.direction, -yawDegrees);
    float near = 0;
    float far = std::numeric_limits<float>::infinity();
    const std::array<std::array<float, 3>, 3> sides{{{origin.x, direction.x, half.x},
                                                     {origin.y, direction.y, half.y},
                                                     {origin.z, direction.z, half.z}}};
    for (const auto& [start, step, limit] : sides) {
        const float a = (-limit - start) / step;
        const float b = (limit - start) / step;
        near = std::fmax(near, std::fmin(a, b));
        far = std::fmin(far, std::fmax(a, b));
    }
    if (near > far) {
        return std::nullopt;
    }
    return near;
}

std::optional<float> hitTriangle(const Ray& ray, const std::array<Vec3, 3>& corners, Faces faces) {
    const Vec3 a = corners[1] - corners[0];
    const Vec3 b = corners[2] - corners[0];
    const Vec3 p = stagekit::cross(ray.direction, b);
    const float scale = stagekit::dot(a, p);
    if (std::abs(scale) < kParallel || (faces == Faces::Front && scale < 0)) {
        return std::nullopt;
    }
    const Vec3 offset = ray.origin - corners[0];
    const float u = stagekit::dot(offset, p) / scale;
    if (u < -kSeam || u > 1 + kSeam) {
        return std::nullopt;
    }
    const Vec3 q = stagekit::cross(offset, a);
    const float v = stagekit::dot(ray.direction, q) / scale;
    if (v < -kSeam || u + v > 1 + kSeam) {
        return std::nullopt;
    }
    const float distance = stagekit::dot(b, q) / scale;
    if (distance <= 0) {
        return std::nullopt;
    }
    return distance;
}

std::optional<float> hitShape(const Ray& ray, const SolidShape& shape, Faces faces) {
    std::optional<float> nearest;
    for (std::size_t triangle = 0; triangle < shape.size(); ++triangle) {
        nearest = nearer(nearest, hitTriangle(ray, shape[triangle], faces));
    }
    return nearest;
}

}  // namespace stageforge
