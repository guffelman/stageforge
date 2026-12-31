#pragma once

#include <filesystem>
#include <set>
#include <string>

#include "project/plugin_sources.hpp"

namespace stageforge {

[[nodiscard]] std::set<std::string> missingCopies(const std::filesystem::path& project,
                                                  const std::filesystem::path& plugin);
[[nodiscard]] FileHashes hashesOf(const std::filesystem::path& project,
                                  const std::set<std::string>& files);
[[nodiscard]] FileHashes refreshCopies(const std::filesystem::path& project,
                                       const std::filesystem::path& before,
                                       const std::filesystem::path& now, FileHashes copies);

}  // namespace stageforge
