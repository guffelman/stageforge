#pragma once

#include "stagekit/formats/collision.hpp"

namespace stageforge {

enum class SurfaceKind { Floor, Wall, HiddenWall, Water, Exit, Void, Passable };

[[nodiscard]] SurfaceKind surfaceKind(const stagekit::Surface& surface, float normalY, bool hidden);

}  // namespace stageforge
