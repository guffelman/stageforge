#include "editor/gizmo.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kThin = 0.018F;
constexpr float kGrab = 0.07F;
constexpr float kTip = 0.06F;
constexpr float kCenter = 0.11F;
constexpr int kRingParts = 48;
constexpr float kParallel = 1e-4F;
constexpr std::array<float, 4> kActive{1, 0.85F, 0.2F, 1};
constexpr std::array<float, 4> kWhite{0.95F, 0.95F, 0.95F, 1};
constexpr std::array<std::array<float, 4>, 3> kAxisTints{
    {{0.93F, 0.26F, 0.28F, 1}, {0.40F, 0.80F, 0.30F, 1}, {0.25F, 0.52F, 0.96F, 1}}};

Instance bar(const Vec3& center, const Vec3& x, const Vec3& y, const Vec3& z,
             const std::array<float, 4>& tint) {
    return {{x.x, y.x, z.x, center.x, x.y, y.y, z.y, center.y, x.z, y.z, z.z, center.z},
            {tint[0], tint[1], tint[2], kSolidMode}};
}

Vec3 rotateY(const Vec3& v, float degrees) {
    const float angle = degrees * std::numbers::pi_v<float> / 180;
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    return {v.x * c + v.z * s, v.y, v.z * c - v.x * s};
}

}  // namespace

Tool readTool(std::string_view name) {
    const auto found = std::ranges::find(kToolNames, name);
    if (found == kToolNames.end()) {
        stagekit::fail("there is no tool called {}", name);
    }
    return static_cast<Tool>(found - kToolNames.begin());
}

Instance box(const Vec3& center, const Vec3& half, const std::array<float, 4>& tint,
             float yawDegrees, float mode) {
    return {stagekit::Placement{center, {0, yawDegrees, 0}, half}.matrix().cells(),
            {tint[0], tint[1], tint[2], mode}};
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

std::optional<float> hitTriangle(const Ray& ray, const stagekit::Triangle& triangle) {
    const Vec3 a = triangle.corners[1] - triangle.corners[0];
    const Vec3 b = triangle.corners[2] - triangle.corners[0];
    const Vec3 p = stagekit::cross(ray.direction, b);
    const float scale = stagekit::dot(a, p);
    if (std::abs(scale) < kParallel) {
        return std::nullopt;
    }
    const Vec3 offset = ray.origin - triangle.corners[0];
    const float u = stagekit::dot(offset, p) / scale;
    if (u < 0 || u > 1) {
        return std::nullopt;
    }
    const Vec3 q = stagekit::cross(offset, a);
    const float v = stagekit::dot(ray.direction, q) / scale;
    if (v < 0 || u + v > 1) {
        return std::nullopt;
    }
    const float distance = stagekit::dot(b, q) / scale;
    if (distance <= 0) {
        return std::nullopt;
    }
    return distance;
}

Vec3 Gizmo::axisOf(std::size_t index) const {
    return tool == Tool::Scale ? rotateY(kAxes[index], yaw) : kAxes[index];
}

std::optional<Vec3> Gizmo::onRing(Handle axis, const Ray& ray) const {
    const Vec3 normal = kAxes[static_cast<std::size_t>(axis)];
    const float distance =
        stagekit::dot(center - ray.origin, normal) / stagekit::dot(ray.direction, normal);
    if (distance <= 0 || !std::isfinite(distance)) {
        return std::nullopt;
    }
    return ray.origin + ray.direction * distance - center;
}

std::optional<Handle> Gizmo::hitRing(const Ray& ray) const {
    std::optional<Handle> best;
    float nearest = std::numeric_limits<float>::infinity();
    for (std::size_t index = 0; index < 3; ++index) {
        if (!hasRing(index)) {
            continue;
        }
        const auto axis = static_cast<Handle>(index);
        const auto point = onRing(axis, ray);
        if (!point || std::abs(stagekit::length(*point) - size) > size * kGrab * 1.5F) {
            continue;
        }
        const float distance = stagekit::length(center + *point - ray.origin);
        if (distance < nearest) {
            nearest = distance;
            best = axis;
        }
    }
    return best;
}

std::optional<Handle> Gizmo::hit(const Ray& ray) const {
    if (tool == Tool::Turn) {
        return hitRing(ray);
    }
    if (hitBox(ray, center, Vec3{1, 1, 1} * (size * kCenter))) {
        return Handle::Center;
    }
    std::optional<Handle> best;
    float nearest = std::numeric_limits<float>::infinity();
    const float grab = size * kGrab;
    for (std::size_t index = 0; index < 3; ++index) {
        const Vec3 half = Vec3{grab, grab, grab} + kAxes[index] * (size * 0.52F - grab);
        const auto distance = hitBox(ray, center + axisOf(index) * (size * 0.55F), half,
                                     tool == Tool::Scale ? yaw : 0);
        if (distance && *distance < nearest) {
            nearest = *distance;
            best = static_cast<Handle>(index);
        }
    }
    return best;
}

void Gizmo::addArrow(std::size_t index, const std::array<float, 4>& tint,
                     std::vector<Instance>& out) const {
    const Vec3 axis = axisOf(index);
    const Vec3 u = axisOf((index + 1) % 3);
    const Vec3 v = axisOf((index + 2) % 3);
    const float half = size * 0.5F;
    const float thin = size * kThin;
    const float tip = size * kTip * (tool == Tool::Scale ? 1.4F : 1.0F);
    out.push_back(bar(center + axis * half, axis * half, u * thin, v * thin, tint));
    out.push_back(bar(center + axis * size, axis * tip, u * tip, v * tip, tint));
}

void Gizmo::addRing(std::size_t index, const std::array<float, 4>& tint,
                    std::vector<Instance>& out) const {
    const Vec3 normal = kAxes[index];
    const Vec3 u = kAxes[(index + 1) % 3];
    const Vec3 v = kAxes[(index + 2) % 3];
    const float half = size * std::numbers::pi_v<float> / kRingParts;
    const float thin = size * kThin;
    for (int part = 0; part < kRingParts; ++part) {
        const float angle = 2 * std::numbers::pi_v<float> * static_cast<float>(part) / kRingParts;
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        const Vec3 outward = u * c + v * s;
        const Vec3 along = v * c - u * s;
        out.push_back(
            bar(center + outward * size, along * half, normal * thin, outward * thin, tint));
    }
}

std::vector<Instance> Gizmo::instances(std::optional<Handle> active) const {
    std::vector<Instance> out;
    for (std::size_t index = 0; index < 3; ++index) {
        const auto tint = active == static_cast<Handle>(index) ? kActive : kAxisTints[index];
        if (tool != Tool::Turn) {
            addArrow(index, tint, out);
        } else if (hasRing(index)) {
            addRing(index, tint, out);
        }
    }
    if (tool != Tool::Turn) {
        out.push_back(box(center, Vec3{1, 1, 1} * (size * kCenter * 0.7F),
                          active == Handle::Center ? kActive : kWhite));
    }
    return out;
}

float Gizmo::along(Handle axis, const Ray& ray) const {
    const Vec3 line = axisOf(static_cast<std::size_t>(axis));
    const Vec3 offset = center - ray.origin;
    const float tilt = stagekit::dot(line, ray.direction);
    const float scale = std::fmax(1 - tilt * tilt, kParallel);
    return (tilt * stagekit::dot(ray.direction, offset) - stagekit::dot(line, offset)) / scale;
}

std::optional<float> Gizmo::angle(Handle axis, const Ray& ray) const {
    const auto point = onRing(axis, ray);
    if (!point) {
        return std::nullopt;
    }
    const auto index = static_cast<std::size_t>(axis);
    const float x = stagekit::dot(*point, kAxes[(index + 1) % 3]);
    const float y = stagekit::dot(*point, kAxes[(index + 2) % 3]);
    return std::atan2(y, x) * 180 / std::numbers::pi_v<float>;
}

Vec3 rotate(const Vec3& degrees, Handle axis, float by) {
    if (axis == Handle::Y) {
        return {degrees.x, degrees.y + by, degrees.z};
    }
    const float angle = by * std::numbers::pi_v<float> / 180;
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    const auto index = static_cast<std::size_t>(axis);
    const Vec3 line = kAxes[index];
    const Vec3 u = kAxes[(index + 1) % 3];
    const Vec3 v = kAxes[(index + 2) % 3];
    const stagekit::Matrix start = stagekit::Placement{{}, degrees}.matrix();
    const auto spin = [&](const Vec3& arm) {
        const Vec3 before = start.direction(arm);
        const float a = stagekit::dot(before, u);
        const float b = stagekit::dot(before, v);
        return line * stagekit::dot(before, line) + u * (a * c - b * s) + v * (a * s + b * c);
    };
    const Vec3 x = spin(kAxes[0]);
    const Vec3 y = spin(kAxes[1]);
    const Vec3 z = spin(kAxes[2]);
    const float flat = std::hypot(z.x, z.z);
    const float degree = 180 / std::numbers::pi_v<float>;
    const float pitch = std::atan2(-z.y, flat) * degree;
    if (flat < kParallel) {
        return {pitch, std::atan2(-x.z, x.x) * degree, 0};
    }
    return {pitch, std::atan2(z.x, z.z) * degree, std::atan2(x.y, y.y) * degree};
}

}  // namespace stageforge
