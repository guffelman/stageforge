#include "ui/topics/view_point.hpp"

#include <cmath>

namespace stageforge {

std::optional<ViewPoint> pointIn(const CameraView& camera, const Area& area,
                                 const stagekit::Vec3& at) {
    const auto point = camera.project(at);
    if (!point || std::abs(point->x) > 1 || std::abs(point->y) > 1) {
        return std::nullopt;
    }
    return ViewPoint{std::round((point->x + 1) / 2 * area.width),
                     std::round((1 - point->y) / 2 * area.height)};
}

}  // namespace stageforge
