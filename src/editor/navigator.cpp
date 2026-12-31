#include "editor/navigator.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <ranges>
#include <vector>

#include "courage/level/angles.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kEyeHeight = 400;
constexpr float kStandBefore = 110;
constexpr float kStartPitch = -0.2F;
constexpr float kOverYaw = 0.6F;
constexpr float kOverPitch = -0.45F;
constexpr float kLookAhead = 1000;

float yawRadians(const Object& object) { return yawDegrees(object) * kPi / 180; }

const Object* findSpawn(const Scene& scene, const auto& accepts) {
    const auto found = std::ranges::find_if(scene.objects(), [&](const auto& entry) {
        return entry.second.isSpawn() && accepts(entry.second);
    });
    return found != scene.objects().end() ? &found->second : nullptr;
}

}  // namespace

void Navigator::standAt(const Object& spawn) {
    camera_.place(spawn.position + Vec3{0, kEyeHeight, 0}, yawRadians(spawn) + kPi, kStartPitch);
}

void Navigator::goToStart() {
    if (const Object* spawn = findSpawn(scene_, [](const Object&) { return true; })) {
        view_.setRoom(view_.roomOf(*spawn));
        standAt(*spawn);
    }
}

void Navigator::lookOver(const stagekit::Bounds& bounds) {
    camera_.place(bounds.center(), kOverYaw, kOverPitch);
    camera_.frame(bounds);
}

void Navigator::goToArrival(const level::Arrival& arrival) {
    const Object* spawn = findSpawn(scene_, [&](const Object& object) {
        return view_.roomOf(object) == arrival.room && arrivalNumber(object) == arrival.spawn;
    });
    if (spawn == nullptr) {
        goToStart();
        return;
    }
    view_.setRoom(arrival.room);
    standAt(*spawn);
    selection_.set(spawn->id);
}

void Navigator::goToRoom(unsigned room) {
    showRoom(room);
    const auto inRoom = [&](const Object& object) { return view_.roomOf(object) == room; };
    if (const Object* spawn = findSpawn(scene_, inRoom)) {
        standAt(*spawn);
    } else if (const stagekit::Bounds* bounds = view_.roomBounds(room)) {
        camera_.frame(*bounds);
    }
}

void Navigator::goTo(const StageView& view) {
    const bool known = std::ranges::any_of(
        scene_.files(), [&](const LayoutFile& file) { return file.room == view.room; });
    (void)view_.enter(std::nullopt);
    view_.setRoom(known ? view.room : std::nullopt);
    view_.setLayer(view.layer);
    camera_.place(view.eye, view.yaw, view.pitch);
    hour_ = view.hour;
}

void Navigator::look(const stagekit::CameraView& view) {
    camera_.aim(view.eye, view.target);
    camera_.setLens(view.fov);
    if (!view_.rooms().current()) {
        camera_.move(view_.rooms().shift(std::nullopt));
    }
}

stagekit::CameraView Navigator::seen() const {
    const StageView from = stageView();
    Camera camera;
    camera.place(from.eye, from.yaw, from.pitch);
    return {from.eye, from.eye + camera.forward() * kLookAhead, camera_.lens()};
}

StageView Navigator::stageView() const {
    Camera camera = camera_;
    if (!view_.rooms().current()) {
        camera.move(view_.rooms().shift(std::nullopt).inverse());
    }
    return {.eye = camera.eye(),
            .yaw = camera.yaw(),
            .pitch = camera.pitch(),
            .hour = hour_,
            .room = view_.rooms().current(),
            .layer = view_.layer()};
}

void Navigator::enterSelected() {
    const Object* object = selection_.object();
    if (object != nullptr && !view_.rooms().current()) {
        camera_.move(view_.enter(view_.roomOf(*object)));
    }
}

void Navigator::showRoom(std::optional<unsigned> room) {
    if (room) {
        camera_.move(view_.enter(room));
    }
    view_.setRoom(room);
    deselectHidden();
}

void Navigator::showLayer(std::optional<unsigned> layer) {
    view_.setLayer(layer);
    deselectHidden();
}

void Navigator::deselectHidden() {
    std::vector<ObjectId> shown;
    for (const Object* object : selection_.objects() | std::views::reverse) {
        if (view_.shows(*object)) {
            shown.push_back(object->id);
        }
    }
    selection_.set(shown);
}

void Navigator::reveal(ObjectId id) {
    selection_.set(id);
    if (const Object* object = selection_.object()) {
        const auto room = view_.roomOf(*object);
        if (!view_.rooms().shows(room)) {
            view_.setRoom(room);
        }
    }
}

void Navigator::frameSelected() {
    std::vector<const Object*> objects = selection_.objects();
    std::erase_if(objects, [&](const Object* object) { return !view_.hasPlace(*object); });
    if (!objects.empty()) {
        camera_.frame(view_.boundsOf(objects));
    }
}

StartPoint Navigator::inFrontOf(const Object& object, const StageView& from) const {
    const float yaw = yawRadians(object);
    const Vec3 front{std::sin(yaw), 0, std::cos(yaw)};
    return {.room = view_.roomOf(object).value_or(0),
            .layer = from.layer.value_or(0),
            .position = object.position + front * kStandBefore,
            .facing = front * -1.0F,
            .hour = from.hour,
            .bits = {}};
}

std::optional<StartPoint> Navigator::standing(const Ray& ray, const Vec3& forward) const {
    const auto ground = picker_.ground(ray);
    if (!ground) {
        return std::nullopt;
    }
    const stagekit::Matrix inside = view_.rooms().shift(ground->room).inverse();
    const Vec3 ahead = inside.direction(forward);
    StartPoint out;
    out.room = ground->room;
    out.position = inside.point(ray.at(ground->distance));
    out.facing = stagekit::normalized(Vec3{ahead.x, 0, ahead.z});
    return out;
}

StartPoint Navigator::spotAhead() const {
    const auto spot = standing(camera_.ray(0, 0, 1), camera_.forward());
    if (!spot) {
        stagekit::fail("look at some ground first, Link goes to the middle of the view");
    }
    return *spot;
}

StartPoint Navigator::startPoint(const StageView& from) const {
    Camera camera;
    camera.place(from.eye, from.yaw, from.pitch);
    if (!from.room) {
        camera.move(view_.rooms().shift(std::nullopt));
    }
    StartPoint out;
    if (const auto below = standing({camera.eye(), {0, -1, 0}}, camera.forward())) {
        out = *below;
        out.layer = from.layer.value_or(0);
        out.hour = from.hour;
        return out;
    }
    const Object* spawn =
        findSpawn(scene_, [&](const Object& object) { return view_.shows(object); });
    if (spawn == nullptr) {
        stagekit::fail("fly over some ground first, that is where the game starts");
    }
    out.layer = from.layer.value_or(0);
    out.hour = from.hour;
    out.room = view_.roomOf(*spawn).value_or(arrivalRoom(*spawn));
    out.position = spawn->position;
    out.facing = {std::sin(yawRadians(*spawn)), 0, std::cos(yawRadians(*spawn))};
    return out;
}

}  // namespace stageforge
