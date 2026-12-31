#include "project/recent_projects.hpp"

#include <algorithm>
#include <iostream>
#include <nlohmann/json.hpp>
#include <utility>

#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::size_t kMostKept = 10;

}  // namespace

RecentProjects::RecentProjects(fs::path file) : file_(std::move(file)) { read(); }

void RecentProjects::read() {
    if (!fs::exists(file_)) {
        return;
    }
    paths_.clear();
    try {
        const json in = stagekit::parseJson(stagekit::readText(file_));
        for (const json& path : in.at("recent")) {
            paths_.emplace_back(path.get<std::string>());
        }
        module_ = in.value("module", "");
    } catch (const std::exception& error) {
        paths_.clear();
        std::cerr << file_.string() << ": " << error.what() << '\n';
    }
}

void RecentProjects::note(const fs::path& root, const fs::path& file) {
    const fs::path& path = fs::exists(file) ? file : root;
    read();
    if (!paths_.empty() && paths_.front() == path) {
        return;
    }
    std::erase(paths_, path);
    std::erase(paths_, root);
    paths_.insert(paths_.begin(), path);
    paths_.resize(std::min(paths_.size(), kMostKept));
    write();
}

void RecentProjects::noteModule(const std::string& id) {
    read();
    if (module_ != id) {
        module_ = id;
        write();
    }
}

void RecentProjects::write() const {
    json recent = json::array();
    for (const fs::path& kept : paths_) {
        recent.push_back(kept.string());
    }
    const json out{{"recent", std::move(recent)}, {"module", module_}};
    stagekit::replaceText(file_, out.dump(2) + "\n");
}

}  // namespace stageforge
