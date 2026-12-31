#pragma once

#include <optional>

#include "render/frame.hpp"
#include "scene/camera.hpp"

namespace stageforge {

struct ViewPoint {
    float left = 0;
    float top = 0;

    bool operator==(const ViewPoint&) const = default;
};

[[nodiscard]] std::optional<ViewPoint> pointIn(const CameraView& camera, const Area& area,
                                               const stagekit::Vec3& at);

}  // namespace stageforge
