#pragma once

#include <filesystem>

namespace stageforge {

void openBlender(const std::filesystem::path& file);
void openFolder(const std::filesystem::path& folder);
void openFile(const std::filesystem::path& file);

}  // namespace stageforge
