#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>

namespace stageforge {

using FileState = std::optional<std::uint64_t>;
using FileStates = std::map<std::string, FileState>;

[[nodiscard]] FileState stateOf(const std::filesystem::path& file);

}  // namespace stageforge
