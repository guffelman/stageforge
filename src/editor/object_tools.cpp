#include "editor/object_tools.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

#include "courage/level/angles.hpp"
#include "courage/level/exits.hpp"
#include "courage/level/layout_patch.hpp"
#include "courage/stage/effects.hpp"
#include "courage/stage/ready_pieces.hpp"
#include "editor/prefab.hpp"
#include "scene/hit.hpp"
#include "scene/level.hpp"
#include "scene/place.hpp"
#include "scene/room_plan.hpp"
#include "scene/switches.hpp"
#include "scene/weather.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

constexpr float kDropHeight = 60;
constexpr float kLampHeight = 250;
constexpr float kExitDepth = 100;
constexpr float kAddDistance = 600;
constexpr float kCopyOffset = 105;
constexpr float kStepBack = 60;
constexpr float kMinFlat = 0.1F;
constexpr float kRoomToSee = 1.2F;
constexpr float kSizesSeen = 60;
constexpr float kLeastSeen = 150;

std::string fullPath(const std::filesystem::path& file) {
    return stagekit::localPath(std::filesystem::absolute(file).lexically_normal().generic_string());
}

Object modelFrom(const std::filesystem::path& file, std::string name, ModelUse use) {
    Object out;
    out.tag = level::kModelList;
    out.name = std::move(name);
    out.model = file.generic_string();
    out.use = use;
    return out;
}

void requireNoPaths(const std::vector<const Object*>& objects) {
    if (std::ranges::any_of(objects, &Object::isPathPoint)) {
        stagekit::fail("a path keeps its number of points, they can only be moved");
    }
}

}  // namespace

void ObjectTools::add(Object object) { place({std::move(object)}, {}); }

stagekit::Vec3 ObjectTools::inView(float distance, float away) const {
    const stagekit::Vec3 forward = camera_.forward();
    const float flat = std::hypot(forward.x, forward.z);
    const float missing = std::fmax(away - distance * flat, 0.0F) / std::fmax(flat, kMinFlat);
    return camera_.eye() + forward * distance + stagekit::Vec3{forward.x, 0, forward.z} * missing;
}

void ObjectTools::turnTo(std::int16_t heading, std::vector<Object>& objects) {
    const stagekit::Vec3 center = objects.front().position;
    const auto turn = static_cast<std::int16_t>(heading - objects.front().angle[1]);
    const auto degrees = static_cast<float>(turn) * stagekit::kDegreesPerUnit;
    for (Object& object : objects) {
        object.position = center + rotateY(object.position - center, degrees);
        object.angle[1] = static_cast<std::int16_t>(object.angle[1] + turn);
    }
}

void ObjectTools::place(std::vector<Object> objects, const Spot& spot) {
    const Ray ray = aim_.value_or(Ray{camera_.eye(), camera_.forward()});
    auto room = view_.rooms().current();
    float distance = kAddDistance;
    if (const auto hit = picker_.ground(ray)) {
        room = hit->room;
        distance = hit->distance;
    }
    Object first = objects.front();
    first.position =
        aim_ ? ray.at(distance) : inView(std::fmax(distance - kStepBack, 0.0F), spot.away);
    first.position.y = floorBelow(first).value_or(first.position.y) + spot.height;
    const stagekit::Vec3 shift = first.position - objects.front().position;
    const std::size_t file = document_.roomFile(room);
    const stagekit::Matrix inside = view_.rooms().shift(room).inverse();
    if (doorSize(first)) {
        turnTo(stagekit::headingOf(camera_.forward() * -1.0F), objects);
    }
    for (Object& object : objects) {
        object.position = object.position + shift;
        object = movedBy(inside, std::move(object));
        object.file = file;
        if (object.isModel()) {
            object.model = modelPath(object.model);
        } else if (!object.isOwn()) {
            object.tag = level::everyLayerList(object.tag);
        }
    }
    fitFirst(objects, document_.scene());
    renumber(objects, document_.scene());
    selection_.set(document_.insert(std::move(objects)));
}

std::string ObjectTools::modelPath(const std::filesystem::path& file) const {
    const std::filesystem::path full = fullPath(document_.folder() / file);
    const std::filesystem::path local =
        full.lexically_relative(fullPath(document_.project().root()));
    if (local.empty() || *local.begin() == "..") {
        return full.generic_string();
    }
    return full.lexically_relative(fullPath(document_.folder())).generic_string();
}

void ObjectTools::addModel(const std::filesystem::path& file) {
    if (std::filesystem::path(modelPath(file)).is_absolute()) {
        document_.bringModel(file);
        return;
    }
    add(modelFrom(file, file.stem().string(), ModelUse::Solid));
}

void ObjectTools::useBlend(const OwnBlendReady& blend) {
    const Object* object = document_.scene().find(blend.object);
    if (object != nullptr && object->model != blend.model) {
        Object after = *object;
        after.model = blend.model;
        document_.edit({after});
    }
}

void ObjectTools::addPiece(const PieceMade& piece) {
    const ModelUse use = piece.solid ? ModelUse::Solid : ModelUse::Shown;
    const Object made = modelFrom(piece.file, piece.title, use);
    if (piece.spots.empty()) {
        place({made}, {.height = 0, .away = piece.size * kRoomToSee});
        return;
    }
    std::vector<Object> planted;
    for (const stagekit::Placement& spot : piece.spots) {
        Object& object = planted.emplace_back(made);
        object.model = modelPath(made.model);
        object.file = document_.roomFile(std::nullopt);
        object.position = spot.position;
        object.angle[1] = stagekit::toAngle(spot.degrees.y);
        object.scale = spot.scale;
    }
    document_.insert(std::move(planted));
}

void ObjectTools::addProp(const std::string& model) {
    if (view_.hasWorld()) {
        const float size = stagekit::length(view_.boxOf({model, {}}).half) * 2 / kUnitsPerMeter;
        add(facingView(
            propFrom({.model = model, .farthest = std::fmax(size * kSizesSeen, kLeastSeen)},
                     *document_.place())));
        return;
    }
    const auto props = std::views::values(document_.scene().objects());
    const auto found = std::ranges::find_if(
        props, [&](const Object& object) { return object.isProp() && object.model == model; });
    if (found == props.end()) {
        stagekit::fail("this place has no {}", model);
    }
    Object prop = ownProp(*found, {});
    prop.angle = {};
    prop.scale = {1, 1, 1};
    add(facingView(std::move(prop)));
}

void ObjectTools::addShape(const Shape& shape) {
    document_.requireOpen();
    const auto file = document_.project().addShape(document_.scene().stage(), shape.file);
    Object object = modelFrom(file, std::string(shape.title), shape.use);
    if (shape.name == "room") {
        addRoom(std::move(object), shape.height);
    } else {
        place({std::move(object)}, {.height = shape.height, .away = 0});
    }
}

void ObjectTools::addRoom(Object room, float height) {
    const Scene& scene = document_.scene();
    const stagekit::Vec3 size = roomSize(room);
    room.plan.emplace();
    room.model = modelPath(room.model);
    const auto put = [&](const Object& near, const NextRoom& next) {
        room.file = near.file;
        room.position = next.room;
        room.angle[1] = next.heading;
    };
    if (const Object* door = selection_.object(); door != nullptr && doorSize(*door)) {
        put(*door, behindDoor(*door, size, scene));
        selection_.set(document_.insert({std::move(room)}));
        return;
    }
    const auto hit = picker_.ground({camera_.eye(), camera_.forward()});
    const Object* other = hit && hit->model ? scene.find(*hit->model) : nullptr;
    const auto next = other != nullptr && other->plan
                          ? besideRoom(*other, size, camera_.forward(), scene)
                          : std::nullopt;
    if (!next) {
        place({std::move(room)}, {.height = height, .away = 0});
        return;
    }
    put(*other, *next);
    const Shape& shape = findShape("doorway");
    Object doorway = modelFrom(document_.project().addShape(scene.stage(), shape.file),
                               std::string(shape.title), shape.use);
    doorway.model = modelPath(doorway.model);
    doorway.file = room.file;
    doorway.position = next->door;
    doorway.angle[1] = next->heading;
    selection_.set(document_.insert({std::move(room), std::move(doorway)}).front());
}

void ObjectTools::addExit() {
    const Scene& scene = document_.scene();
    const std::vector<level::Arrival> arrivals = arrivalsIn(scene);
    if (arrivals.empty()) {
        stagekit::fail("add an arrival point first, an exit has to lead somewhere");
    }
    add(facingView(level::newExit({.stage = scene.stage(),
                                   .spawn = static_cast<std::uint8_t>(arrivals.front().spawn),
                                   .room = static_cast<std::uint8_t>(arrivals.front().room)})));
}

void ObjectTools::addArrival() { add(facingView(level::newArrival())); }

void ObjectTools::addWeather() { add(newWeather()); }

void ObjectTools::addLight() {
    document_.requireCustom("light");
    if (const Object* light = findLight(document_.scene())) {
        selection_.set(light->id);
    } else {
        selection_.set(document_.insert({newLight(document_.project().firstLight())}));
    }
}

void ObjectTools::addLamp() {
    document_.requireCustom("a lamp");
    place({level::newLamp()}, {.height = kLampHeight, .away = 0});
}

void ObjectTools::setLight(StageLight light) {
    if (const Object* object = findLight(document_.scene())) {
        Object after = *object;
        after.light = std::make_shared<const StageLight>(std::move(light));
        document_.edit({after});
    }
}

Object ObjectTools::facingView(Object object) const {
    object.angle[1] = stagekit::headingOf(camera_.forward());
    return object;
}

std::vector<const Object*> ObjectTools::chosen() const {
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
    std::vector<const Object*> objects = chosen();
    requireNoPaths(objects);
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

ObjectGroup ObjectTools::selectedGroup() const {
    ObjectGroup out{document_.folder(), {}};
    for (const Object* object : replaceable()) {
        out.objects.push_back(movedBy(view_.shift(*object), *object));
    }
    return out;
}

void ObjectTools::copy() {
    if (ObjectGroup group = selectedGroup(); !group.objects.empty()) {
        clipboard_ = std::move(group);
    }
}

void ObjectTools::paste() {
    if (canPaste()) {
        placeGroup(clipboard_);
    }
}

void ObjectTools::placeGroup(ObjectGroup group) {
    document_.requireOpen();
    moveInto(group, document_.folder());
    place(std::move(group.objects), {});
}

void ObjectTools::keepPrefab(const std::string& title) {
    if (document_.place() != nullptr) {
        stagekit::fail("props cannot be kept as a prefab yet");
    }
    writePrefab(document_.files().root(), title, selectedGroup());
    document_.files().scan();
}

void ObjectTools::addPrefab(const std::string& name) {
    placeGroup(readPrefab(document_.files().root(), name));
}

void ObjectTools::selectAll() {
    std::vector<ObjectId> ids;
    for (const auto& [id, object] : document_.scene().objects()) {
        if (!object.isFixed() && !object.isStockProp() && view_.shows(object)) {
            ids.push_back(id);
        }
    }
    selection_.set(ids);
}

std::optional<float> ObjectTools::floorBelow(const Object& object) const {
    const Ray down{object.position + stagekit::Vec3{0, kDropHeight, 0}, {0, -1, 0}};
    const auto hit = picker_.ground(down, selection_.ids(), Picker::floorFor(object));
    const float depth = stagekit::level::isExitBox(object) ? kExitDepth : 0;
    return hit ? std::optional(down.origin.y - hit->distance - depth) : std::nullopt;
}

void ObjectTools::dropToGround() {
    std::vector<Object> dropped;
    for (const Object* object : chosen()) {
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
        after.setScript(name);
        document_.edit({after});
    }
}

void ObjectTools::setScriptValue(const std::string& name,
                                 const std::optional<stagekit::OptionValue>& value) {
    if (const Object* object = selection_.object()) {
        Object after = *object;
        if (value) {
            after.scriptValues[name] = *value;
        } else {
            after.scriptValues.erase(name);
        }
        document_.edit({after});
    }
}

void ObjectTools::addEffect(unsigned number) {
    Object effect;
    effect.name = stagekit::kEffectActor;
    effect.params = ~stagekit::kEffectNumber | number;
    effect.angle = {};
    add(std::move(effect));
}

void ObjectTools::addReady(const std::string& name) {
    std::vector<Object> objects;
    for (const stagekit::PieceActor& actor : stagekit::readyPiece(name)) {
        Object& object = objects.emplace_back();
        object.name = actor.name;
        object.tag = actor.list;
        object.params = actor.params;
        object.position = actor.position;
        object.angle = actor.angle;
        object.scale = actor.scale;
    }
    if (!placeInWall(objects)) {
        place(std::move(objects), {});
    }
}

bool ObjectTools::placeInWall(std::vector<Object>& objects) {
    const Object* room = selection_.object();
    if (aim_ || room == nullptr || !room->plan || !doorSize(objects.front())) {
        return false;
    }
    const auto next = besideRoom(*room, level::kPlainRoom, camera_.forward(), document_.scene());
    if (!next) {
        return false;
    }
    turnTo(next->heading, objects);
    const stagekit::Vec3 shift = next->door - objects.front().position;
    for (Object& object : objects) {
        object.position = object.position + shift;
        object.file = room->file;
    }
    renumber(objects, document_.scene());
    selection_.set(document_.insert(std::move(objects)));
    return true;
}

void ObjectTools::setLinks(ObjectId id, std::vector<ScriptLink> links) {
    for (const ScriptLink& link : links) {
        if (const Object* target = document_.scene().find(link.target);
            target != nullptr && !target->takesScript()) {
            stagekit::fail("a script can only be linked to an actor or a creature");
        }
    }
    if (const Object* object = document_.scene().find(id)) {
        Object after = *object;
        after.scriptLinks = std::move(links);
        document_.edit({after});
    }
}

std::filesystem::path ObjectTools::newScript(std::string_view text) {
    const Object* object = selection_.object();
    if (object == nullptr || !object->takesScript()) {
        stagekit::fail("select an actor or a creature to give a script to");
    }
    const std::string name = stagekit::createScript(document_.folder(), object->name, text);
    setScript(name);
    return stagekit::scriptFile(document_.folder(), name);
}

}  // namespace stageforge
