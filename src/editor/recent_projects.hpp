#pragma once

#include <filesystem>
#include <vector>

#include "scene/level.hpp"
#include "stagekit/level/project.hpp"

namespace stageforge {

class RecentProjects {
public:
    explicit RecentProjects(std::filesystem::path file);

    void note(const level::Project& project);

    [[nodiscard]] const std::vector<std::filesystem::path>& paths() const { return paths_; }

private:
    std::filesystem::path file_;
    std::vector<std::filesystem::path> paths_;
};

}  // namespace stageforge
