#include "editor/object_tools.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

#include "scene/exits.hpp"
#include "scene/layout_patch.hpp"
#include "scene/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {
namespace {

constexpr float kDropHeight = 60;
constexpr float kAddDistance = 600;
constexpr float kCopyOffset = 105;
constexpr float kStepBack = 60;
constexpr float kHalfTurn = 32768;

std::string fullPath(const std::filesystem::path& file) {
    return localPath(std::filesystem::absolute(file).lexically_normal().generic_string());
}

}  // namespace

void ObjectTools::add(Object object) {
    if (object.isModel() && !document_.isCustom()) {
        stagekit::fail("make a new stage first, then add {} to it", object.name);
    }
    const Ray ray{camera_.eye(), camera_.forward()};
    auto room = view_.rooms().current();
    float distance = kAddDistance;
    if (const auto hit = view_.ground(ray)) {
        room = hit->room;
        distance = hit->distance;
    }
    object.position = ray.origin + ray.direction * std::fmax(distance - kStepBack, 0);
    if (const auto floor = floorBelow(object)) {
        object.position.y = *floor;
    }
    if (!object.isModel()) {
        object.tag = everyLayerList(object.tag);
    }
    selection_.set(document_.insert(std::move(object), document_.roomFile(room)));
}

void ObjectTools::addModel(const std::filesystem::path& file) {
    Object model;
    model.tag = kModelList;
    model.name = file.stem().string();
    model.model = fullPath(file);
    add(std::move(model));
}

void ObjectTools::addExit() {
    const Scene& scene = document_.scene();
    const std::vector<Arrival> arrivals = arrivalsIn(scene);
    if (arrivals.empty()) {
        stagekit::fail("add an arrival point first, an exit has to lead somewhere");
    }
    add(facingView(newExit({.stage = scene.stage(),
                            .spawn = static_cast<std::uint8_t>(arrivals.front().spawn),
                            .room = static_cast<std::uint8_t>(arrivals.front().room)})));
}

void ObjectTools::addArrival() { add(facingView(newArrival())); }

Object ObjectTools::facingView(Object object) const {
    const stagekit::Vec3 forward = camera_.forward();
    const float turn = std::atan2(forward.x, forward.z) / std::numbers::pi_v<float>;
    object.angle[1] =
        static_cast<std::int16_t>(std::clamp(turn * kHalfTurn, -kHalfTurn, kHalfTurn - 1));
    return object;
}

const Object* ObjectTools::movable() const {
    const Object* object = selection_.object();
    if (object != nullptr && object->isExitRow()) {
        stagekit::fail(
            "the ground, doors and people use this exit by its number, so it has to stay");
    }
    return object;
}

void ObjectTools::remove() {
    if (const Object* object = movable()) {
        document_.remove(object->id);
        selection_.clear();
    }
}

void ObjectTools::duplicate() {
    if (const Object* object = movable()) {
        Object copy = *object;
        copy.position.x += kCopyOffset;
        selection_.set(document_.insert(std::move(copy), object->file));
    }
}

void ObjectTools::copy() {
    if (const Object* object = movable()) {
        clipboard_ = *object;
        if (object->isModel()) {
            clipboard_->model = fullPath(document_.folder() / object->model);
        }
    }
}

void ObjectTools::paste() {
    if (clipboard_) {
        add(*clipboard_);
    }
}

std::optional<float> ObjectTools::floorBelow(const Object& object) const {
    const Ray down{object.position + stagekit::Vec3{0, kDropHeight, 0}, {0, -1, 0}};
    const auto hit = view_.ground(down, object.id, SceneView::waterUnder(object));
    return hit ? std::optional(down.origin.y - hit->distance) : std::nullopt;
}

void ObjectTools::dropToGround() {
    const Object* object = movable();
    if (object == nullptr) {
        return;
    }
    const auto floor = floorBelow(*object);
    if (!floor) {
        stagekit::fail("there is no ground below this");
    }
    Object after = *object;
    after.position.y = *floor;
    document_.edit(after);
}

void ObjectTools::setScript(const std::string& name) {
    if (const Object* object = selection_.object()) {
        Object after = *object;
        after.script = name;
        document_.edit(after);
    }
}

std::filesystem::path ObjectTools::newScript(std::string_view text) {
    const Object* object = selection_.object();
    if (object == nullptr || object->isModel()) {
        stagekit::fail("select an actor to give a script to");
    }
    const std::string name = createScript(document_.folder(), object->name, text);
    setScript(name);
    return scriptFile(document_.folder(), name);
}

}  // namespace stageforge
