#include "scene/room_plan.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>

#include "scene/angles.hpp"
#include "scene/hit.hpp"

namespace stageforge {
namespace {

using stagekit::Matrix;
using stagekit::Vec3;
using stagekit::shapes::DoorSize;
using stagekit::shapes::Doorway;
using stagekit::shapes::kSides;
using stagekit::shapes::kWallDepth;
using stagekit::shapes::WallFrame;

constexpr std::string_view kDoorwayModel = "doorway";
constexpr DoorSize kDoorwaySize{300, 340};
constexpr float kReach = 250;
constexpr float kTouch = 45;
constexpr float kLevel = 120;
constexpr float kFlat = 5;
constexpr float kParallel = 0.99F;
constexpr float kCorner = 40;

struct Wall {
    Vec3 center;
    Vec3 outward;
    Vec3 right;
    float width = 0;
};

Matrix frameOf(const Object& object) {
    stagekit::Placement place = object.placement();
    place.scale = {1, 1, 1};
    return place.matrix();
}

std::vector<Wall> wallsOf(const Object& room) {
    const Matrix frame = frameOf(room);
    std::vector<Wall> out;
    for (const auto side : kSides) {
        const WallFrame wall = stagekit::shapes::wallFrame(side, roomSize(room));
        out.push_back({frame.point(wall.outward * wall.distance), frame.direction(wall.outward),
                       frame.direction(wall.right), wall.width});
    }
    return out;
}

std::vector<const Object*> othersOf(const Object& object, const Scene& scene,
                                    const std::set<ObjectId>& moving) {
    std::vector<const Object*> out;
    for (const auto& [id, other] : scene.objects()) {
        if (id != object.id && other.file == object.file && !moving.contains(id)) {
            out.push_back(&other);
        }
    }
    return out;
}

Object doorInWall(Object door, const DoorSize& size, const std::vector<const Object*>& others) {
    Nearest<Object> nearest;
    for (const Object* room : others) {
        if (!room->plan) {
            continue;
        }
        const float height = door.position.y - room->position.y;
        if (height < -kLevel || height > roomSize(*room).y) {
            continue;
        }
        for (const Wall& wall : wallsOf(*room)) {
            const Vec3 away = door.position - wall.center;
            const float shift = kWallDepth - dot(away, wall.outward);
            const float along = dot(away, wall.right);
            const float space = wall.width / 2 - size.width / 2 - kCorner;
            if (std::abs(shift) > kReach || std::abs(along) > wall.width / 2 || space < 0) {
                continue;
            }
            Object placed = door;
            const float slide = std::clamp(along, -space, space) - along;
            placed.position = placed.position + wall.outward * shift + wall.right * slide;
            if (height < kLevel) {
                placed.position.y = room->position.y;
            }
            const bool facesOut = dot(facingOf(door.angle[1]), wall.outward) > 0;
            placed.angle[1] = headingOf(wall.outward * (facesOut ? 1.0F : -1.0F));
            nearest.offer(std::abs(shift), placed);
        }
    }
    return nearest.value.value_or(door);
}

struct Opening {
    Wall wall;
    bool isDoor = false;
};

std::vector<Opening> openingsOf(const std::vector<const Object*>& others) {
    std::vector<Opening> out;
    for (const Object* other : others) {
        if (other->plan) {
            for (Wall& wall : wallsOf(*other)) {
                wall.center = wall.center + wall.outward * kWallDepth;
                out.push_back({wall, false});
            }
        } else if (const auto size = doorSize(*other)) {
            const Vec3 facing = facingOf(other->angle[1]);
            const Vec3 right = cross(facing, {0, 1, 0});
            out.push_back({{other->position, facing, right, size->width}, true});
            out.push_back({{other->position, facing * -1.0F, right, size->width}, true});
        }
    }
    return out;
}

Object roomByOthers(Object room, const std::vector<const Object*>& others) {
    Nearest<Vec3> nearest;
    const std::vector<Opening> openings = openingsOf(others);
    for (const Wall& wall : wallsOf(room)) {
        for (const auto& [other, isDoor] : openings) {
            if (dot(wall.outward, other.outward) > -kParallel) {
                continue;
            }
            const Vec3 away = other.center - (wall.center + wall.outward * kWallDepth);
            const float shift = dot(away, wall.outward);
            const float along = dot(away, wall.right);
            const float reach = (wall.width + (isDoor ? -other.width : other.width)) / 2;
            if (std::abs(shift) > kReach || std::abs(along) >= reach || std::abs(away.y) > kReach) {
                continue;
            }
            Vec3 by = wall.outward * shift;
            by.y = std::abs(away.y) < kLevel ? away.y : 0;
            if (std::abs(along) < kLevel) {
                by = by + wall.right * along;
            }
            nearest.offer(std::abs(shift), by);
        }
    }
    room.position = room.position + nearest.value.value_or(Vec3{});
    return room;
}

bool isTaken(const Vec3& place, const Object& near, const Scene& scene) {
    return std::ranges::any_of(scene.objects(), [&](const auto& entry) {
        const Object& other = entry.second;
        if (!other.plan || other.file != near.file) {
            return false;
        }
        const Vec3 at = frameOf(other).inverse().point(place);
        const Vec3 half = roomSize(other) * 0.5F;
        return std::abs(at.x) < half.x && std::abs(at.z) < half.z && at.y > -kLevel &&
               at.y < 2 * half.y;
    });
}

NextRoom behind(const Vec3& door, const Vec3& way, const Vec3& size) {
    return {door + way * (kWallDepth + size.z / 2), door, headingOf(way * -1.0F)};
}

}  // namespace

Vec3 roomSize(const Object& room) {
    return {kPlainRoom.x * room.scale.x, kPlainRoom.y * room.scale.y, kPlainRoom.z * room.scale.z};
}

std::optional<DoorSize> doorSize(const Object& object) {
    if (!object.isModel()) {
        return stagekit::shapes::doorSize(object.name);
    }
    if (!std::filesystem::path(object.model).stem().string().ends_with(kDoorwayModel)) {
        return std::nullopt;
    }
    return DoorSize{kDoorwaySize.width * object.scale.x, kDoorwaySize.height * object.scale.y};
}

std::vector<Doorway> doorwaysOf(const Object& room, const Scene& scene) {
    const Matrix inside = frameOf(room).inverse();
    const Vec3 size = roomSize(room);
    std::vector<Doorway> out;
    for (const Object* door : othersOf(room, scene, {})) {
        const auto opening = doorSize(*door);
        if (!opening) {
            continue;
        }
        const Vec3 at = inside.point(door->position);
        const Vec3 facing = inside.direction(facingOf(door->angle[1]));
        for (const auto side : kSides) {
            const WallFrame wall = stagekit::shapes::wallFrame(side, size);
            const float depth = dot(at, wall.outward) - wall.distance;
            const float along = dot(at, wall.right);
            if (std::abs(depth - kWallDepth) < kTouch && std::abs(along) < wall.width / 2 &&
                std::abs(dot(facing, wall.outward)) > kParallel && at.y > -kFlat && at.y < size.y) {
                out.push_back(
                    {side, along, at.y < kFlat ? 0 : at.y, opening->width, opening->height});
            }
        }
    }
    return out;
}

unsigned freeRoomNumber(const Scene& scene, const std::vector<Object>& added) {
    unsigned last = 0;
    const auto count = [&](const Object& object) {
        if (object.plan) {
            last = std::max(last, object.plan->number);
        }
    };
    for (const auto& [id, object] : scene.objects()) {
        count(object);
    }
    std::ranges::for_each(added, count);
    return last + 1;
}

std::vector<ObjectId> insideRoom(const Object& room, const Scene& scene) {
    const Matrix inside = frameOf(room).inverse();
    const Vec3 half = roomSize(room) * 0.5F;
    constexpr float kEdge = kWallDepth + kFlat;
    std::vector<ObjectId> out;
    for (const Object* object : othersOf(room, scene, {})) {
        const Vec3 at = inside.point(object->position);
        if (!object->plan && !object->isFixed() && std::abs(at.x) < half.x + kEdge &&
            std::abs(at.z) < half.z + kEdge && at.y > -kEdge && at.y < 2 * half.y) {
            out.push_back(object->id);
        }
    }
    return out;
}

NextRoom behindDoor(const Object& door, const Vec3& size, const Scene& scene) {
    const Vec3 back = facingOf(door.angle[1]) * -1.0F;
    const NextRoom out = behind(door.position, back, size);
    return isTaken(out.room, door, scene) ? behind(door.position, back * -1.0F, size) : out;
}

std::optional<NextRoom> besideRoom(const Object& room, const Vec3& size, const Vec3& direction,
                                   const Scene& scene) {
    std::vector<Wall> walls = wallsOf(room);
    std::ranges::sort(walls, std::ranges::greater{},
                      [&](const Wall& wall) { return dot(wall.outward, direction); });
    for (const Wall& wall : walls) {
        const NextRoom out = behind(wall.center + wall.outward * kWallDepth, wall.outward, size);
        if (!isTaken(out.room, room, scene)) {
            return out;
        }
    }
    return std::nullopt;
}

void fitFirst(std::vector<Object>& objects, const Scene& scene) {
    std::set<ObjectId> moving;
    for (const Object& object : objects) {
        moving.insert(object.id);
    }
    const Object& first = objects.front();
    const std::vector<const Object*> others = othersOf(first, scene, moving);
    Object placed = first;
    if (first.plan) {
        placed = roomByOthers(first, others);
    } else if (const auto size = doorSize(first)) {
        placed = doorInWall(first, *size, others);
    }
    if (placed != first) {
        const Matrix way = frameOf(placed) * frameOf(first).inverse();
        for (Object& object : objects) {
            object = movedBy(way, std::move(object));
        }
        objects.front() = std::move(placed);
    }
}

}  // namespace stageforge
