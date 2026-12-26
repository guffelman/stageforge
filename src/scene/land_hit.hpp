#pragma once

#include <optional>

#include "courage/level/land.hpp"
#include "scene/camera.hpp"

namespace stageforge {

[[nodiscard]] std::optional<float> hitLand(const stagekit::level::Land& land, const Ray& ray);

}  // namespace stageforge
