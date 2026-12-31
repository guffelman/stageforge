#pragma once

#include <vector>

#include "stagekit/formats/image.hpp"

namespace stageforge {

[[nodiscard]] std::vector<stagekit::Image> cutLevels(const stagekit::Image& full, float cut);

}  // namespace stageforge
