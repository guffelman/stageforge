#pragma once

#include <filesystem>
#include <vector>

namespace stageforge {

class RecentProjects {
public:
    explicit RecentProjects(std::filesystem::path file);

    void note(const std::filesystem::path& root, const std::filesystem::path& file);

    [[nodiscard]] const std::vector<std::filesystem::path>& paths() const { return paths_; }

private:
    std::filesystem::path file_;
    std::vector<std::filesystem::path> paths_;
};

}  // namespace stageforge
