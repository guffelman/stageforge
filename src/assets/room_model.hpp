#pragma once

#include <filesystem>

#include "scene/scene.hpp"
#include "stagekit/import/scene.hpp"

namespace stageforge {

[[nodiscard]] stagekit::Scene roomScene(const std::filesystem::path& looks, const Object& room);

}  // namespace stageforge
