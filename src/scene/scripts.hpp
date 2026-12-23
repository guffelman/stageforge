#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace stageforge {

inline constexpr std::string_view kStageScript = "stage";

[[nodiscard]] std::filesystem::path scriptFile(const std::filesystem::path& folder,
                                               std::string_view name);
[[nodiscard]] std::vector<std::string> scriptsIn(const std::filesystem::path& folder);
[[nodiscard]] std::string createScript(const std::filesystem::path& folder,
                                       const std::string& title, std::string_view text);
void createStageScript(const std::filesystem::path& folder, std::string_view text);

}  // namespace stageforge
