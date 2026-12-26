#include "editor/point_tool.hpp"

#include <array>

#include "editor/gizmo.hpp"
#include "scene/level.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr Vec3 kPost{8, 100, 8};
constexpr std::array<float, 4> kSpotTint{0.3F, 0.85F, 0.4F, 1};
constexpr std::array<float, 4> kObjectTint{0.25F, 0.5F, 1, 1};

}  // namespace

std::optional<Pointed> PointTool::find(const Pointer& pointer) const {
    const std::optional<ObjectId> id = picker_.pick(pointer.ray);
    const Object* object = id ? scene_.find(*id) : nullptr;
    if (object != nullptr && !object->isModel()) {
        return Pointed{view_.shift(*object).point(object->position), id};
    }
    if (const auto hit = picker_.ground(pointer.ray)) {
        return Pointed{pointer.ray.at(hit->distance), std::nullopt};
    }
    return std::nullopt;
}

void PointTool::press(const Pointer& pointer) {
    hover(pointer);
    if (hovered_) {
        pointed_ = hovered_;
        ++revision_;
    }
}

std::vector<Instance> PointTool::instances() const {
    if (!hovered_) {
        return {};
    }
    return {box(hovered_->point + Vec3{0, kPost.y, 0}, kPost,
                hovered_->object ? kObjectTint : kSpotTint)};
}

}  // namespace stageforge
