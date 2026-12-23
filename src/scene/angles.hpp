#pragma once

#include <cstdint>

#include "scene/scene.hpp"

namespace stageforge {

[[nodiscard]] std::int16_t toAngle(float degrees);
[[nodiscard]] std::int16_t headingOf(const stagekit::Vec3& direction);
[[nodiscard]] float yawDegrees(const Object& object);

}  // namespace stageforge
