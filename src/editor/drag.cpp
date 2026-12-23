#include "editor/drag.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "scene/layout_patch.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kMoveStep = 50;
constexpr float kTurnStep = 15;

std::int16_t toAngle(float degrees) {
    return static_cast<std::int16_t>(std::lround(degrees / stagekit::kDegreesPerUnit));
}

float snap(float value, float step) { return std::round(value / step) * step; }

}  // namespace

Drag::Drag(const Gizmo& gizmo, Handle handle, Object start, const Ray& ray)
    : gizmo_(gizmo),
      handle_(handle),
      start_(std::move(start)),
      grab_(gizmo.tool == Tool::Turn ? gizmo.angle(handle, ray).value_or(0) : along(ray)) {}

float Drag::along(const Ray& ray) const {
    return gizmo_.along(handle_ == Handle::Center ? Handle::Y : handle_, ray);
}

Object Drag::apply(const Ray& ray, bool snapping) const {
    if (gizmo_.tool == Tool::Turn) {
        return turned(ray, snapping);
    }
    if (gizmo_.tool == Tool::Scale) {
        return scaled(ray, snapping);
    }
    return moved(ray, snapping);
}

Object Drag::moved(const Ray& ray, bool snapping) const {
    Object out = start_;
    const float shift = along(ray) - grab_;
    const Vec3 axis = kAxes[static_cast<std::size_t>(handle_)];
    out.position = out.position + axis * (snapping ? snap(shift, kMoveStep) : shift);
    return out;
}

Object Drag::turned(const Ray& ray, bool snapping) const {
    Object out = start_;
    const float turn = gizmo_.angle(handle_, ray).value_or(grab_) - grab_;
    const Vec3 degrees = start_.placement().degrees;
    if (handle_ == Handle::Y) {
        const float yaw = degrees.y + turn;
        out.angle[1] = toAngle(snapping ? snap(yaw, kTurnStep) : yaw);
        return out;
    }
    const Vec3 after = rotate(degrees, handle_, snapping ? snap(turn, kTurnStep) : turn);
    out.angle = {toAngle(after.x), toAngle(after.y), toAngle(after.z)};
    return out;
}

Object Drag::scaled(const Ray& ray, bool snapping) const {
    Object out = start_;
    const bool all = handle_ == Handle::Center;
    const float reach = along(ray);
    float ratio = reach / std::fmax(grab_, 1.0F);
    if (all) {
        ratio = std::exp((reach - grab_) / gizmo_.size);
    }
    // The game stores an actor's scale in tenths.
    const bool rounded = !out.isModel() || snapping;
    const float largest = out.isModel() ? kMaxModelScale : kMaxScale;
    const auto scale = [&](float& value, Handle axis) {
        if (all || handle_ == axis) {
            const float size = value * ratio;
            value = std::clamp(rounded ? snap(size, kScaleStep) : size, kScaleStep, largest);
        }
    };
    scale(out.scale.x, Handle::X);
    scale(out.scale.y, Handle::Y);
    scale(out.scale.z, Handle::Z);
    return out;
}

}  // namespace stageforge
