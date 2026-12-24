#pragma once

#include <map>
#include <set>
#include <vector>

#include "scene/scene.hpp"
#include "stagekit/formats/collision.hpp"

namespace stageforge {

using RoomGround = std::map<unsigned, const stagekit::Collision*>;
using RoomPlaces = std::map<unsigned, stagekit::Matrix>;

[[nodiscard]] RoomPlaces placeRooms(const Scene& scene,
                                    const std::vector<std::set<unsigned>>& groups,
                                    const RoomGround& ground);

}  // namespace stageforge
