#pragma once

#include <filesystem>
#include <string>

namespace stageforge {

[[nodiscard]] std::filesystem::path safePath(const std::filesystem::path& folder,
                                             const std::filesystem::path& name);
[[nodiscard]] std::string localPath(std::string path);

}  // namespace stageforge
