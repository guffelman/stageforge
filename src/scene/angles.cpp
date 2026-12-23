#include "scene/angles.hpp"

#include <cmath>
#include <numbers>

namespace stageforge {

// Exactly half a turn is 32768, which has to wrap to -32768.
std::int16_t toAngle(float degrees) {
    return static_cast<std::int16_t>(std::lround(degrees / stagekit::kDegreesPerUnit));
}

std::int16_t headingOf(const stagekit::Vec3& direction) {
    return toAngle(std::atan2(direction.x, direction.z) * 180 / std::numbers::pi_v<float>);
}

float yawDegrees(const Object& object) {
    return static_cast<float>(object.angle[1]) * stagekit::kDegreesPerUnit;
}

}  // namespace stageforge
