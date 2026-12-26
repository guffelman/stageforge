#include "editor/drag.hpp"

#include <cmath>
#include <utility>

#include "courage/level/layout_patch.hpp"
#include "scene/hit.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/angles.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kMoveStep = 50;
constexpr float kTurnStep = 15;

float snap(float value, float step) { return std::round(value / step) * step; }

}  // namespace

Drag::Drag(const Gizmo& gizmo, Handle handle, std::vector<Object> start, const Ray& ray)
    : gizmo_(gizmo),
      handle_(handle),
      start_(std::move(start)),
      grab_(gizmo.tool == Tool::Turn ? gizmo.angle(handle, ray).value_or(0) : along(ray)) {}

float Drag::along(const Ray& ray) const {
    return gizmo_.along(handle_ == Handle::Center ? Handle::Y : handle_, ray);
}

std::vector<Object> Drag::apply(const Ray& ray, bool snapping) const {
    if (gizmo_.tool == Tool::Turn) {
        return turned(ray, snapping);
    }
    if (gizmo_.tool == Tool::Scale) {
        return scaled(ray, snapping);
    }
    return moved(ray, snapping);
}

std::vector<Object> Drag::shifted(const Vec3& by) const {
    std::vector<Object> out = start_;
    for (Object& object : out) {
        object.position = object.position + by;
    }
    return out;
}

std::vector<Object> Drag::moved(const Ray& ray, bool snapping) const {
    const float shift = along(ray) - grab_;
    return shifted(kAxes[static_cast<std::size_t>(handle_)] *
                   (snapping ? snap(shift, kMoveStep) : shift));
}

std::vector<Object> Drag::turned(const Ray& ray, bool snapping) const {
    std::vector<Object> out = start_;
    const float turn = gizmo_.angle(handle_, ray).value_or(grab_) - grab_;
    const Vec3 degrees = first().placement().degrees;
    if (handle_ != Handle::Y) {
        const Vec3 after = rotate(degrees, handle_, snapping ? snap(turn, kTurnStep) : turn);
        out.front().angle = {stagekit::toAngle(after.x), stagekit::toAngle(after.y),
                             stagekit::toAngle(after.z)};
        return out;
    }
    const float by = snapping ? snap(degrees.y + turn, kTurnStep) - degrees.y : turn;
    for (Object& object : out) {
        object.angle[1] = stagekit::toAngle(object.placement().degrees.y + by);
        if (isGroup()) {
            object.position = gizmo_.center + rotateY(object.position - gizmo_.center, by);
        }
    }
    return out;
}

std::vector<Object> Drag::scaled(const Ray& ray, bool snapping) const {
    std::vector<Object> out = start_;
    const bool all = handle_ == Handle::Center;
    const float reach = along(ray);
    const float ratio =
        all ? std::exp((reach - grab_) / gizmo_.size) : reach / std::fmax(grab_, 1.0F);
    for (Object& object : out) {
        object = resized(std::move(object), ratio, snapping);
        if (isGroup() && all) {
            object.position = gizmo_.center + (object.position - gizmo_.center) * ratio;
        }
    }
    return out;
}

Object Drag::resized(Object object, float ratio, bool snapping) const {
    const auto resize = [&](float size, Handle axis) {
        if (handle_ != Handle::Center && handle_ != axis) {
            return size;
        }
        return snapping ? snap(size * ratio, level::kScaleStep) : size * ratio;
    };
    const Vec3& size = object.scale;
    object.scale = fitScale(
        object, {resize(size.x, Handle::X), resize(size.y, Handle::Y), resize(size.z, Handle::Z)});
    return object;
}

}  // namespace stageforge
