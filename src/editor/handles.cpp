#include "editor/handles.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "scene/angles.hpp"
#include "scene/layout_patch.hpp"

namespace stageforge {
namespace {

constexpr float kSizeOnScreen = 0.16F;
constexpr float kMinSize = 20;

}  // namespace

std::optional<Gizmo> Handles::gizmo() const {
    const std::vector<const Object*> objects = selection_.objects();
    const bool fits = std::ranges::none_of(objects, [&](const Object* object) {
        return object->isFixed() || (tool_ == Tool::Scale && !hasScale(object->tag));
    });
    if (objects.empty() || !fits) {
        return std::nullopt;
    }
    const stagekit::Vec3 center = view_.boundsOf(objects).center();
    const float size =
        std::fmax(stagekit::length(center - camera_.eye()) * kSizeOnScreen, kMinSize);
    const Object first = movedBy(view_.shift(*objects.front()), *objects.front());
    return Gizmo{tool_, center, size, yawDegrees(first),
                 objects.size() == 1 && objects.front()->isModel()};
}

void Handles::hover(const Pointer& pointer) {
    const auto shown = gizmo();
    hovered_ = shown ? shown->hit(pointer.ray) : std::nullopt;
}

void Handles::press(const Pointer& pointer) {
    hover(pointer);
    if (!hovered_ || pointer.add) {
        pick(pointer);
        return;
    }
    std::vector<Object> start;
    for (const Object* object : selection_.objects()) {
        start.push_back(movedBy(view_.shift(*object), *object));
    }
    gesture_.emplace<Drag>(*gizmo(), *hovered_, std::move(start), pointer.ray);
}

void Handles::pick(const Pointer& pointer) {
    gesture_.emplace<BoxSelect>(pointer);
    const auto id = picker_.pick(pointer.ray);
    if (!pointer.add) {
        selection_.set(id);
    } else if (id) {
        selection_.toggle(*id);
    }
}

void Handles::drag(const Pointer& pointer) {
    if (auto* box = std::get_if<BoxSelect>(&gesture_)) {
        box->stretch(pointer);
    } else if (const auto* drag = std::get_if<Drag>(&gesture_)) {
        moveObjects(*drag, pointer);
    }
}

void Handles::moveObjects(const Drag& drag, const Pointer& pointer) {
    if (!drag.followsGround()) {
        preview(drag.apply(pointer.ray, pointer.snap != snapping_));
        return;
    }
    const Object& first = drag.first();
    if (const auto hit = picker_.ground(pointer.ray, selection_.ids(), Picker::floorFor(first))) {
        preview(drag.shifted(pointer.ray.origin + pointer.ray.direction * hit->distance -
                             first.position));
    }
}

void Handles::preview(std::vector<Object> objects) {
    for (Object& object : objects) {
        object = movedBy(view_.shift(object).inverse(), std::move(object));
    }
    document_.preview(std::move(objects));
}

void Handles::release() {
    if (const auto* box = std::get_if<BoxSelect>(&gesture_)) {
        box->apply(picker_, camera_, selection_);
    } else if (std::holds_alternative<Drag>(gesture_)) {
        document_.finishPreview();
    }
    gesture_ = {};
}

void Handles::reset() {
    hovered_.reset();
    if (std::holds_alternative<Drag>(gesture_)) {
        document_.finishPreview();
    }
    gesture_ = {};
}

std::optional<ScreenBox> Handles::box() const {
    const auto* box = std::get_if<BoxSelect>(&gesture_);
    return box != nullptr ? box->area() : std::nullopt;
}

std::vector<Instance> Handles::instances() const {
    const auto shown = gizmo();
    if (!shown) {
        return {};
    }
    const auto* drag = std::get_if<Drag>(&gesture_);
    return shown->instances(drag != nullptr ? drag->handle() : hovered_);
}

}  // namespace stageforge
