#include "editor/handles.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <utility>

#include "courage/level/angles.hpp"
#include "courage/level/layout_patch.hpp"
#include "scene/level.hpp"
#include "scene/room_plan.hpp"

namespace stageforge {
namespace {

constexpr float kSizeOnScreen = 0.16F;
constexpr float kMinSize = 20;
constexpr float kLayerReach = 60;

}  // namespace

std::optional<Gizmo> Handles::gizmo() const {
    const std::vector<const Object*> objects = selection_.objects();
    const bool fits = std::ranges::none_of(objects, [&](const Object* object) {
        return object->isFixed() || (tool_ == Tool::Scale && !level::hasScale(object->tag));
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
    gesture_.emplace<Drag>(*gizmo(), *hovered_, grabbed(), pointer.ray);
}

std::vector<Object> Handles::grabbed() const {
    std::vector<const Object*> objects = selection_.objects();
    if (tool_ != Tool::Scale) {
        std::set<ObjectId> known = selection_.ids();
        for (const Object* room : selection_.objects()) {
            if (!room->plan) {
                continue;
            }
            for (const ObjectId id : insideRoom(*room, document_.scene())) {
                if (known.insert(id).second) {
                    objects.push_back(document_.scene().find(id));
                }
            }
        }
    }
    std::vector<Object> out;
    for (const Object* object : objects) {
        out.push_back(movedBy(view_.shift(*object), *object));
    }
    return out;
}

bool Handles::pickLayer(const Pointer& pointer) {
    if (!layers_.anyShown()) {
        return false;
    }
    const auto wall = picker_.ground(pointer.ray, {}, Picker::Layer::Everything);
    const float farthest = wall ? wall->distance + kLayerReach : std::numeric_limits<float>::max();
    auto hit = layers_.pick(pointer.ray, farthest);
    layers_.select(hit ? std::optional(std::move(hit->shape)) : std::nullopt);
    if (hit) {
        selection_.clear();
    }
    return hit.has_value();
}

void Handles::pick(const Pointer& pointer) {
    gesture_.emplace<BoxSelect>(pointer);
    if (!pointer.add && pickLayer(pointer)) {
        return;
    }
    const auto id = picker_.pick(pointer.ray);
    if (!id) {
        if (!pointer.add) {
            selection_.clear();
        }
        return;
    }
    const std::vector<ObjectId> parts = world_.partsOf(*id, picksWhole_);
    if (!pointer.add) {
        selection_.set(parts);
    } else {
        selection_.toggle(parts);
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
        preview(drag.apply(pointer.ray, pointer.snap != snapping_),
                tool_ == Tool::Move && !pointer.snap);
        return;
    }
    const Object& first = drag.first();
    if (const auto hit = picker_.ground(pointer.ray, selection_.ids(), Picker::floorFor(first))) {
        preview(drag.shifted(pointer.ray.origin + pointer.ray.direction * hit->distance -
                             first.position),
                !pointer.snap);
    }
}

void Handles::preview(std::vector<Object> objects, bool fits) {
    for (Object& object : objects) {
        object = movedBy(view_.shift(object).inverse(), std::move(object));
    }
    if (fits && selection_.objects().size() == 1) {
        fitFirst(objects, document_.scene());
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
