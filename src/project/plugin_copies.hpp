#pragma once

#include <filesystem>

namespace stageforge {

void refreshCopies(const std::filesystem::path& project, const std::filesystem::path& before,
                   const std::filesystem::path& now);

}  // namespace stageforge
