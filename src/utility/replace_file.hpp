#pragma once

#include <filesystem>
#include <string_view>

#include "stagekit/utility/bytes.hpp"

namespace stageforge {

void replaceFile(const std::filesystem::path& file, stagekit::ByteView data);
void replaceText(const std::filesystem::path& file, std::string_view text);

}  // namespace stageforge
