#include "project/project_links.hpp"

#include <algorithm>
#include <filesystem>
#include <iterator>
#include <set>
#include <string>

#include "courage/level/mod_builder.hpp"
#include "stagekit/project/project_info.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

void refuseLink(const fs::path& path) {
    if (fs::is_symlink(path)) {
        stagekit::fail("{} is a link to another place, so this project was not opened",
                       path.string());
    }
}

}  // namespace

void refuseLinks(const level::Project& project) {
    std::set<std::string> folders{std::string(stagekit::kModFolder),
                                  std::string(stagekit::kPlayFolder), "places", "maps"};
    for (const auto& stages :
         {project.info().stages, project.customStages(), level::exportedStages(project.root())}) {
        std::ranges::copy(stages, std::inserter(folders, folders.end()));
    }
    for (const std::string& name : folders) {
        const fs::path folder = project.root() / name;
        refuseLink(folder);
        if (!fs::is_directory(folder)) {
            continue;
        }
        for (const auto& entry : fs::recursive_directory_iterator(folder)) {
            refuseLink(entry.path());
        }
    }
}

}  // namespace stageforge
