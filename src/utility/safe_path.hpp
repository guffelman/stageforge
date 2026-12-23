#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace stageforge {

[[nodiscard]] std::filesystem::path safePath(const std::filesystem::path& folder,
                                             const std::filesystem::path& name);
[[nodiscard]] std::string localPath(std::string path);
[[nodiscard]] std::string plainName(std::string_view title, std::string_view fallback);

}  // namespace stageforge
