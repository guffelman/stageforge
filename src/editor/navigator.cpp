#include "editor/navigator.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <ranges>
#include <vector>

#include "scene/angles.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kEyeHeight = 400;
constexpr float kStartPitch = -0.2F;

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

void Navigator::goToArrival(const Arrival& arrival) {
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

StartPoint Navigator::startPoint(const StageView& from) const {
    StartPoint out;
    out.layer = from.layer.value_or(0);
    out.hour = from.hour;
    Camera camera;
    camera.place(from.eye, from.yaw, from.pitch);
    if (!from.room) {
        camera.move(view_.rooms().shift(std::nullopt));
    }
    const Ray down{camera.eye(), {0, -1, 0}};
    if (const auto below = picker_.ground(down)) {
        out.room = below->room;
        const stagekit::Matrix inside = view_.rooms().shift(below->room).inverse();
        out.position = inside.point(down.at(below->distance));
        const Vec3 forward = inside.direction(camera.forward());
        out.facing = stagekit::normalized(Vec3{forward.x, 0, forward.z});
        return out;
    }
    const Object* spawn =
        findSpawn(scene_, [&](const Object& object) { return view_.shows(object); });
    if (spawn == nullptr) {
        stagekit::fail("fly over some ground first, that is where the game starts");
    }
    out.room = view_.roomOf(*spawn).value_or(arrivalRoom(*spawn));
    out.position = spawn->position;
    out.facing = {std::sin(yawRadians(*spawn)), 0, std::cos(yawRadians(*spawn))};
    return out;
}

}  // namespace stageforge
