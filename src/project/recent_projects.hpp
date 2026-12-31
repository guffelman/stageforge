#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace stageforge {

class RecentProjects {
public:
    explicit RecentProjects(std::filesystem::path file);

    void note(const std::filesystem::path& root, const std::filesystem::path& file);
    void noteModule(const std::string& id);

    [[nodiscard]] const std::vector<std::filesystem::path>& paths() const { return paths_; }
    [[nodiscard]] const std::string& module() const { return module_; }

private:
    void read();
    void write() const;

    std::filesystem::path file_;
    std::vector<std::filesystem::path> paths_;
    std::string module_;
};

}  // namespace stageforge
