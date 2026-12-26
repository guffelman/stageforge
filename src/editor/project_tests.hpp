#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "editor/project_files.hpp"
#include "stagekit/link/game_link.hpp"

namespace stageforge {

[[nodiscard]] std::vector<stagekit::TestScript> pickTests(const ProjectFiles& files,
                                                          std::string_view file,
                                                          std::string_view name);
[[nodiscard]] std::string createTest(const std::filesystem::path& root, const std::string& title,
                                     std::string_view text = {});

}  // namespace stageforge
