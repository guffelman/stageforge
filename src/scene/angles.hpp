#pragma once

#include <cstdint>

#include "scene/scene.hpp"

namespace stageforge {

[[nodiscard]] std::int16_t toAngle(float degrees);
[[nodiscard]] std::int16_t headingOf(const stagekit::Vec3& direction);
[[nodiscard]] stagekit::Vec3 facingOf(std::int16_t heading);
[[nodiscard]] float yawDegrees(const Object& object);
[[nodiscard]] Object movedBy(const stagekit::Matrix& way, Object object);

}  // namespace stageforge
