#pragma once

#include <cstddef>

#include "stagekit/plugin/asset.hpp"

namespace stageforge {

[[nodiscard]] float spanOf(const stagekit::AssetMesh& mesh, const stagekit::Matrix& place,
                           std::size_t uvSet);

}  // namespace stageforge
