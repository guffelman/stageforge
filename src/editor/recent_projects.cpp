#include "editor/recent_projects.hpp"

#include <algorithm>
#include <iostream>
#include <nlohmann/json.hpp>
#include <utility>

#include "scene/level.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::size_t kMostKept = 10;

}  // namespace

RecentProjects::RecentProjects(fs::path file) : file_(std::move(file)) {
    if (!fs::exists(file_)) {
        return;
    }
    try {
        const json in = json::parse(stagekit::readText(file_));
        for (const json& path : in.at("recent")) {
            paths_.emplace_back(path.get<std::string>());
        }
    } catch (const std::exception& error) {
        paths_.clear();
        std::cerr << file_.string() << ": " << error.what() << '\n';
    }
}

void RecentProjects::note(const level::Project& project) {
    const fs::path& path = project.isSaved() ? project.file() : project.root();
    if (!paths_.empty() && paths_.front() == path) {
        return;
    }
    std::erase(paths_, path);
    std::erase(paths_, project.root());
    paths_.insert(paths_.begin(), path);
    paths_.resize(std::min(paths_.size(), kMostKept));
    json recent = json::array();
    for (const fs::path& kept : paths_) {
        recent.push_back(kept.string());
    }
    stagekit::replaceText(file_, json{{"recent", std::move(recent)}}.dump(2) + "\n");
}

}  // namespace stageforge
