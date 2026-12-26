#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "editor/object_group.hpp"

namespace stageforge {

[[nodiscard]] std::filesystem::path prefabFolder(const std::filesystem::path& root,
                                                 const std::string& name);
[[nodiscard]] std::vector<std::string> prefabsIn(const std::filesystem::path& root);
void writePrefab(const std::filesystem::path& root, const std::string& title, ObjectGroup group);
[[nodiscard]] ObjectGroup readPrefab(const std::filesystem::path& root, const std::string& name);

}  // namespace stageforge
