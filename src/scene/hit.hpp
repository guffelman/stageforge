#pragma once

#include <array>
#include <limits>
#include <optional>

#include "assets/solid_shape.hpp"
#include "scene/camera.hpp"
#include "stagekit/formats/collision.hpp"

namespace stageforge {

inline constexpr float kSeam = 1e-4F;

enum class Faces { Both, Front };

template <typename Value>
struct Nearest {
    float distance = std::numeric_limits<float>::infinity();
    std::optional<Value> value;

    void offer(std::optional<float> at, const Value& offered) {
        if (at && *at < distance) {
            distance = *at;
            value = offered;
        }
    }
};

[[nodiscard]] inline std::optional<float> nearer(std::optional<float> a, std::optional<float> b) {
    return !a || (b && *b < *a) ? b : a;
}

[[nodiscard]] stagekit::Vec3 rotateY(const stagekit::Vec3& v, float degrees);
[[nodiscard]] std::optional<float> hitBox(const Ray& ray, const stagekit::Vec3& center,
                                          const stagekit::Vec3& half, float yawDegrees = 0);
[[nodiscard]] std::optional<float> hitTriangle(const Ray& ray,
                                               const std::array<stagekit::Vec3, 3>& corners,
                                               Faces faces = Faces::Both);
[[nodiscard]] std::optional<float> hitShape(const Ray& ray, const SolidShape& shape,
                                            Faces faces = Faces::Both);

}  // namespace stageforge
