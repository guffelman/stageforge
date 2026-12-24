#pragma once

#include <vector>

#include "assets/room_mesh.hpp"
#include "stagekit/stage/room.hpp"

namespace stageforge {

[[nodiscard]] MeshData solidMesh(const stagekit::Room& room);
[[nodiscard]] MeshData solidMesh(const stagekit::Collision& collision,
                                 const std::vector<bool>& hidden);

}  // namespace stageforge
