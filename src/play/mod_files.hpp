#pragma once

#include <map>
#include <string>
#include <vector>

#include "stagekit/framework/mod.hpp"

namespace stageforge {

struct StageScripts {
    std::map<std::string, std::string> scripts;
    std::vector<stagekit::ScriptPlace> placed;
    bool operator==(const StageScripts&) const = default;
};

struct ModScripts {
    std::map<std::string, std::string> actors;
    std::map<std::string, StageScripts> stages;
    std::map<std::string, std::string> shaders;
    bool operator==(const ModScripts&) const = default;
};

struct ModFiles {
    std::map<std::string, stagekit::Bytes> overrides;
    std::map<std::string, stagekit::Bytes> sounds;
    ModScripts scripts;
    bool operator==(const ModFiles&) const = default;
};

}  // namespace stageforge
