#include "editor/object_tools.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "scene/angles.hpp"
#include "scene/exits.hpp"
#include "scene/layout_patch.hpp"
#include "scene/scripts.hpp"
#include "scene/weather.hpp"
#include "stagekit/utility/error.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {
namespace {

constexpr float kDropHeight = 60;
constexpr float kAddDistance = 600;
constexpr float kCopyOffset = 105;
constexpr float kStepBack = 60;
constexpr float kMinFlat = 0.1F;
constexpr float kRoomToSee = 1.2F;

std::string fullPath(const std::filesystem::path& file) {
    return localPath(std::filesystem::absolute(file).lexically_normal().generic_string());
}

Object modelFrom(const std::filesystem::path& file, std::string name, ModelUse use) {
    Object out;
    out.tag = kModelList;
    out.name = std::move(name);
    out.model = file.string();
    out.use = use;
    return out;
}

}  // namespace

void ObjectTools::add(Object object) { place({std::move(object)}, {}); }

stagekit::Vec3 ObjectTools::inView(float distance, float away) const {
    const stagekit::Vec3 forward = camera_.forward();
    const float flat = std::hypot(forward.x, forward.z);
    const float missing = std::fmax(away - distance * flat, 0.0F) / std::fmax(flat, kMinFlat);
    return camera_.eye() + forward * distance + stagekit::Vec3{forward.x, 0, forward.z} * missing;
}

void ObjectTools::place(std::vector<Object> objects, const Spot& spot) {
    const Ray ray{camera_.eye(), camera_.forward()};
    auto room = view_.rooms().current();
    float distance = kAddDistance;
    if (const auto hit = picker_.ground(ray)) {
        room = hit->room;
        distance = hit->distance;
    }
    Object first = objects.front();
    first.position = inView(std::fmax(distance - kStepBack, 0.0F), spot.away);
    first.position.y = floorBelow(first).value_or(first.position.y) + spot.height;
    const stagekit::Vec3 shift = first.position - objects.front().position;
    const std::size_t file = document_.roomFile(room);
    const stagekit::Matrix inside = view_.rooms().shift(room).inverse();
    for (Object& object : objects) {
        object.position = object.position + shift;
        object = movedBy(inside, std::move(object));
        object.file = file;
        if (object.isModel()) {
            object.model = modelPath(object.model);
        } else {
            object.tag = everyLayerList(object.tag);
        }
    }
    selection_.set(document_.insert(std::move(objects)));
}

std::string ObjectTools::modelPath(const std::filesystem::path& file) const {
    const std::filesystem::path full = fullPath(file);
    const std::filesystem::path local = full.lexically_relative(fullPath(document_.folder()));
    const bool inside = !local.empty() && *local.begin() != "..";
    return (inside ? local : full).generic_string();
}

void ObjectTools::addModel(const std::filesystem::path& file) {
    add(modelFrom(file, file.stem().string(), ModelUse::Solid));
}

void ObjectTools::addPiece(const PieceMade& piece) {
    const ModelUse use = piece.solid ? ModelUse::Solid : ModelUse::Shown;
    place({modelFrom(piece.file, piece.title, use)},
          {.height = 0, .away = piece.size * kRoomToSee});
}

void ObjectTools::addShape(const Shape& shape) {
    document_.requireOpen();
    const auto file = document_.project().addShape(document_.scene().stage(), shape.file);
    place({modelFrom(file, std::string(shape.title), shape.use)},
          {.height = shape.height, .away = 0});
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

void ObjectTools::addWeather() { add(newWeather()); }

void ObjectTools::addLight() {
    document_.requireCustom("light");
    if (const Object* light = findLight(document_.scene())) {
        selection_.set(light->id);
    } else {
        selection_.set(document_.insert({newLight(document_.project().firstLight())}));
    }
}

void ObjectTools::setLight(StageLight light) {
    if (const Object* object = findLight(document_.scene())) {
        Object after = *object;
        after.light = std::make_shared<const StageLight>(std::move(light));
        document_.edit({after});
    }
}

Object ObjectTools::facingView(Object object) const {
    object.angle[1] = headingOf(camera_.forward());
    return object;
}

std::vector<const Object*> ObjectTools::movable() const {
    std::vector<const Object*> objects = selection_.objects();
    if (std::ranges::any_of(objects, &Object::isExitRow)) {
        stagekit::fail(
            "the ground, doors and people use this exit by its number, so it has to stay");
    }
    if (std::ranges::any_of(objects, &Object::isLight)) {
        stagekit::fail("a stage has one light and sky, so it has to stay");
    }
    if (std::ranges::any_of(objects, [](const Object* one) { return one->name == kPlayerName; })) {
        stagekit::fail("Link belongs to the game, and can only be moved");
    }
    return objects;
}

std::vector<const Object*> ObjectTools::replaceable() const {
    std::vector<const Object*> objects = movable();
    if (std::ranges::any_of(objects, &Object::isPathPoint)) {
        stagekit::fail("a path keeps its number of points, they can only be moved");
    }
    return objects;
}

void ObjectTools::remove() {
    if (const auto objects = replaceable(); !objects.empty()) {
        document_.remove(objects);
        selection_.clear();
    }
}

void ObjectTools::duplicate() {
    std::vector<Object> copies;
    for (const Object* object : replaceable()) {
        copies.push_back(*object);
        copies.back().position.x += kCopyOffset;
    }
    if (!copies.empty()) {
        selection_.set(document_.insert(std::move(copies)));
    }
}

void ObjectTools::copy() {
    std::vector<Object> copies;
    for (const Object* object : replaceable()) {
        copies.push_back(*object);
        if (object->isModel()) {
            copies.back().model = fullPath(document_.folder() / object->model);
        }
    }
    if (!copies.empty()) {
        clipboard_ = std::move(copies);
    }
}

void ObjectTools::paste() {
    if (canPaste()) {
        place(clipboard_, {});
    }
}

void ObjectTools::selectAll() {
    std::vector<ObjectId> ids;
    for (const auto& [id, object] : document_.scene().objects()) {
        if (!object.isFixed() && view_.shows(object)) {
            ids.push_back(id);
        }
    }
    selection_.set(ids);
}

std::optional<float> ObjectTools::floorBelow(const Object& object) const {
    const Ray down{object.position + stagekit::Vec3{0, kDropHeight, 0}, {0, -1, 0}};
    const auto hit = picker_.ground(down, selection_.ids(), Picker::floorFor(object));
    return hit ? std::optional(down.origin.y - hit->distance) : std::nullopt;
}

void ObjectTools::dropToGround() {
    std::vector<Object> dropped;
    for (const Object* object : movable()) {
        const stagekit::Matrix shift = view_.shift(*object);
        Object shown = movedBy(shift, *object);
        if (const auto floor = floorBelow(shown)) {
            shown.position.y = *floor;
            dropped.push_back(*object);
            dropped.back().position.y = shift.inverse().point(shown.position).y;
        }
    }
    if (dropped.empty() && selection_.object() != nullptr) {
        stagekit::fail("there is no ground below this");
    }
    document_.edit(dropped);
}

void ObjectTools::setScript(const std::string& name) {
    if (const Object* object = selection_.object()) {
        Object after = *object;
        after.script = name;
        document_.edit({after});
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
