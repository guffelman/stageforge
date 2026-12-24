#pragma once

#include <filesystem>

namespace stageforge {

void openBlender(const std::filesystem::path& file);
void openFolder(const std::filesystem::path& folder);
void openPicture(const std::filesystem::path& file);
void openFile(const std::filesystem::path& file);

}  // namespace stageforge
