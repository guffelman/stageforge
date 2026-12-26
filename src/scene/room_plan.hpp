#pragma once

#include <optional>
#include <set>
#include <vector>

#include "scene/scene.hpp"
#include "stagekit/stage/room_shape.hpp"

namespace stageforge {

inline constexpr stagekit::Vec3 kPlainRoom{1000, 500, 1000};

[[nodiscard]] stagekit::Vec3 roomSize(const Object& room);
[[nodiscard]] std::optional<stagekit::shapes::DoorSize> doorSize(const Object& object);
[[nodiscard]] std::vector<stagekit::shapes::Doorway> doorwaysOf(const Object& room,
                                                                const Scene& scene);
[[nodiscard]] unsigned freeRoomNumber(const Scene& scene, const std::vector<Object>& added);
[[nodiscard]] std::vector<ObjectId> insideRoom(const Object& room, const Scene& scene);
struct NextRoom {
    stagekit::Vec3 room;
    stagekit::Vec3 door;
    std::int16_t heading = 0;
};

[[nodiscard]] NextRoom behindDoor(const Object& door, const stagekit::Vec3& size,
                                  const Scene& scene);
[[nodiscard]] std::optional<NextRoom> besideRoom(const Object& room, const stagekit::Vec3& size,
                                                 const stagekit::Vec3& direction,
                                                 const Scene& scene);
void fitFirst(std::vector<Object>& objects, const Scene& scene);

}  // namespace stageforge
