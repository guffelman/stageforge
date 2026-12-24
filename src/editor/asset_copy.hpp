#pragma once

#include <filesystem>
#include <string>

namespace stageforge {

[[nodiscard]] std::string copyIn(const std::filesystem::path& root, const std::string& name,
                                 const std::filesystem::path& from);

}  // namespace stageforge
