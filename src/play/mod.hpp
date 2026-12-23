#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "scene/scene.hpp"
#include "stagekit/utility/bytes.hpp"

namespace stageforge {

struct Mod {
    std::string stage;
    std::string title;
    bool isNew = false;
    std::map<std::string, stagekit::Bytes> overrides;
    std::map<std::string, std::string> scripts;
    std::vector<Object> scripted;
};

void readScripts(const std::filesystem::path& project, const Scene& scene, Mod& mod);

}  // namespace stageforge
