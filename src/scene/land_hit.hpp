#pragma once

#include <optional>

#include "scene/camera.hpp"
#include "stagekit/level/land.hpp"

namespace stageforge {

[[nodiscard]] std::optional<float> hitLand(const stagekit::level::Land& land, const Ray& ray);

}  // namespace stageforge
