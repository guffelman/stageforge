#pragma once

#include <vector>

#include "assets/room_mesh.hpp"

namespace stageforge {

[[nodiscard]] MeshData solidMesh(const stagekit::Collision& collision,
                                 const std::vector<bool>& hidden);

}  // namespace stageforge
