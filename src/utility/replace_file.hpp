#pragma once

#include <filesystem>
#include <string_view>

namespace stageforge {

void replaceText(const std::filesystem::path& file, std::string_view text);

}  // namespace stageforge
