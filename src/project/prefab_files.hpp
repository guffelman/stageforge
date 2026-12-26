#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace stageforge {

inline constexpr std::string_view kPrefabFile = "prefab.json";

[[nodiscard]] std::filesystem::path prefabFolder(const std::filesystem::path& root,
                                                 const std::string& name);
[[nodiscard]] std::vector<std::string> prefabsIn(const std::filesystem::path& root);

}  // namespace stageforge
