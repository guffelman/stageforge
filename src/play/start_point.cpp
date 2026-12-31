#include "play/start_point.hpp"

#include "stagekit/utility/angles.hpp"

namespace stageforge {
namespace {

constexpr float kEyeHeight = 2;
constexpr float kLookHeight = 1.3F;
constexpr float kEyeDistance = 4;
constexpr float kStageUnitsPerMeter = 100;

}  // namespace

stagekit::CameraPose cameraBehind(const stagekit::Vec3& position, const stagekit::Vec3& facing,
                                  float unitsPerMeter) {
    const stagekit::Vec3 up{0, unitsPerMeter, 0};
    return {.eye = position + up * kEyeHeight - facing * (kEyeDistance * unitsPerMeter),
            .target = position + up * kLookHeight};
}

stagekit::StartPlace toPlace(const std::string& stage, const StartPoint& from) {
    return {.stage = stage,
            .room = from.room,
            .layer = from.layer,
            .position = from.position,
            .angle = stagekit::headingOf(from.facing),
            .camera =
                from.camera.value_or(cameraBehind(from.position, from.facing, kStageUnitsPerMeter)),
            .hour = from.hour,
            .weather = from.weather,
            .memory = {},
            .bits = from.bits};
}

}  // namespace stageforge
