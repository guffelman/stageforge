#pragma once

#include <string>

#include "courage/level/project.hpp"
#include "scene/level.hpp"

namespace stageforge {

[[nodiscard]] std::string moduleOf(const level::Project& project);

}  // namespace stageforge
