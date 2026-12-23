#include "editor/handles.hpp"

#include <cmath>

#include "scene/layout_patch.hpp"

namespace stageforge {
namespace {

constexpr float kSizeOnScreen = 0.16F;
constexpr float kMinSize = 20;

}  // namespace

std::optional<Gizmo> Handles::gizmo() const {
    const Object* object = selection_.object();
    if (object == nullptr || object->isExitRow() ||
        (tool_ == Tool::Scale && !hasScale(object->tag))) {
        return std::nullopt;
    }
    const stagekit::Vec3 center = view_.boundingBox(*object).center;
    const float size =
        std::fmax(stagekit::length(center - camera_.eye()) * kSizeOnScreen, kMinSize);
    return Gizmo{tool_, center, size, yawDegrees(*object), object->isModel()};
}

void Handles::hover(const Pointer& pointer) {
    const auto shown = gizmo();
    hovered_ = shown ? shown->hit(pointer.ray) : std::nullopt;
}

bool Handles::press(const Pointer& pointer) {
    hover(pointer);
    if (!hovered_) {
        selection_.set(view_.pick(pointer.ray));
        return false;
    }
    drag_.emplace(*gizmo(), *hovered_, *selection_.object(), pointer.ray);
    return true;
}

void Handles::drag(const Pointer& pointer) {
    if (!drag_) {
        return;
    }
    Object after = drag_->start();
    if (!drag_->followsGround()) {
        after = drag_->apply(pointer.ray, pointer.snap != snapping_);
    } else if (const auto hit = view_.ground(pointer.ray, after.id, SceneView::waterUnder(after))) {
        after.position = pointer.ray.origin + pointer.ray.direction * hit->distance;
    }
    document_.preview(after);
}

void Handles::release() {
    if (drag_) {
        drag_.reset();
        document_.finishPreview();
    }
}

void Handles::reset() {
    hovered_.reset();
    drag_.reset();
}

std::vector<Instance> Handles::instances() const {
    const auto shown = gizmo();
    if (!shown) {
        return {};
    }
    return shown->instances(drag_ ? drag_->handle() : hovered_);
}

}  // namespace stageforge
