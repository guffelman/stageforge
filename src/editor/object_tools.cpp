#include "editor/object_tools.hpp"

#include <utility>

#include "scene/layout_patch.hpp"
#include "scene/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {
namespace {

constexpr float kDropHeight = 60;
constexpr float kAddDistance = 600;
constexpr float kCopyOffset = 105;
constexpr std::string_view kActorList = "ACTR";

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
    object.position = ray.origin + ray.direction * distance;
    auto file = document_.findFile(object.tag, room);
    if (!object.isModel() && (!file || recordSize(object.tag) == 0)) {
        object.tag = kActorList;
        file = document_.findFile(object.tag, room);
    }
    if (!file) {
        stagekit::fail("this room has no actor list to add to");
    }
    selection_.set(document_.insert(std::move(object), *file));
}

void ObjectTools::addModel(const std::filesystem::path& file) {
    Object model;
    model.tag = kModelList;
    model.name = file.stem().string();
    model.model = fullPath(file);
    add(std::move(model));
}

void ObjectTools::remove() {
    if (const auto id = selection_.id()) {
        document_.remove(*id);
        selection_.clear();
    }
}

void ObjectTools::duplicate() {
    if (const Object* object = selection_.object()) {
        Object copy = *object;
        copy.position.x += kCopyOffset;
        selection_.set(document_.insert(std::move(copy), object->file));
    }
}

void ObjectTools::copy() {
    if (const Object* object = selection_.object()) {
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

void ObjectTools::dropToGround() {
    const Object* object = selection_.object();
    if (object == nullptr) {
        return;
    }
    const Ray down{object->position + stagekit::Vec3{0, kDropHeight, 0}, {0, -1, 0}};
    const auto hit = view_.ground(down, object->id);
    if (!hit) {
        stagekit::fail("there is no ground below this");
    }
    Object after = *object;
    after.position.y = down.origin.y - hit->distance;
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
