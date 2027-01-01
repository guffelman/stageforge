#pragma once

#include <filesystem>
#include <functional>

namespace stageforge {

using Writer = std::function<void(const std::filesystem::path& root)>;

}  // namespace stageforge
