#pragma once

#include <filesystem>
#include <string>

namespace stageforge {

[[nodiscard]] std::string copyIn(const std::filesystem::path& root, const std::string& name,
                                 const std::filesystem::path& from);
[[nodiscard]] std::string shareModel(const std::filesystem::path& file,
                                     const std::filesystem::path& folder);
[[nodiscard]] std::string bringModel(const std::filesystem::path& file,
                                     const std::filesystem::path& folder);

}  // namespace stageforge
