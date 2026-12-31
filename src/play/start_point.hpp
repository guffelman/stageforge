#pragma once

#include <optional>
#include <string>
#include <vector>

#include "stagekit/framework/start_place.hpp"

namespace stageforge {

struct StartPoint {
    unsigned room = 0;
    unsigned layer = 0;
    stagekit::Vec3 position;
    stagekit::Vec3 facing{0, 0, 1};
    float hour = 12;
    std::string weather;
    std::vector<stagekit::StageBit> bits;
    std::optional<stagekit::CameraPose> camera;
};

[[nodiscard]] stagekit::CameraPose cameraBehind(const stagekit::Vec3& position,
                                                const stagekit::Vec3& facing, float unitsPerMeter);
[[nodiscard]] stagekit::StartPlace toPlace(const std::string& stage, const StartPoint& from);

}  // namespace stageforge
