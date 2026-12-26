#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "editor/object_group.hpp"

namespace stageforge {

void writePrefab(const std::filesystem::path& root, const std::string& title, ObjectGroup group);
[[nodiscard]] ObjectGroup readPrefab(const std::filesystem::path& root, const std::string& name);

}  // namespace stageforge
