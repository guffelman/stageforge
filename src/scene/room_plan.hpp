#pragma once

#include <optional>
#include <set>
#include <vector>

#include "scene/level.hpp"
#include "stagekit/level/room_plan.hpp"

namespace stageforge {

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
