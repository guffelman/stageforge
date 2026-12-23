#include "editor/navigator.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kEyeHeight = 400;
constexpr float kStartPitch = -0.2F;
constexpr std::uint32_t kRoomMask = 0x3F;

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

void Navigator::showRoom(std::optional<unsigned> room) {
    view_.setRoom(room);
    deselectHidden();
}

void Navigator::showLayer(std::optional<unsigned> layer) {
    view_.setLayer(layer);
    deselectHidden();
}

void Navigator::deselectHidden() {
    if (const Object* object = selection_.object(); object != nullptr && !view_.shows(*object)) {
        selection_.clear();
    }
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
    if (const Object* object = selection_.object(); object != nullptr && view_.hasPlace(*object)) {
        const auto [center, half] = view_.boundingBox(*object);
        stagekit::Bounds bounds;
        bounds.add(center - half);
        bounds.add(center + half);
        camera_.frame(bounds);
    }
}

StartPoint Navigator::startPoint() const {
    StartPoint out;
    out.layer = view_.layer().value_or(0);
    out.hour = hour_;
    const Ray down{camera_.eye(), {0, -1, 0}};
    if (const auto below = view_.ground(down)) {
        out.room = below->room;
        out.position = down.origin + down.direction * below->distance;
        const Vec3 forward = camera_.forward();
        out.facing = stagekit::normalized(Vec3{forward.x, 0, forward.z});
        return out;
    }
    const Object* spawn =
        findSpawn(scene_, [&](const Object& object) { return view_.shows(object); });
    if (spawn == nullptr) {
        stagekit::fail("fly over some ground first, that is where the game starts");
    }
    // The low six bits of a PLYR record's params hold its room.
    out.room = view_.roomOf(*spawn).value_or(spawn->params & kRoomMask);
    out.position = spawn->position;
    out.facing = {std::sin(yawRadians(*spawn)), 0, std::cos(yawRadians(*spawn))};
    return out;
}

}  // namespace stageforge
