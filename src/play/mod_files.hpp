#pragma once

#include <cstdint>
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
    std::map<std::string, std::string> modules;
    std::map<std::string, StageScripts> stages;
    std::map<std::string, std::string> shaders;
    std::map<std::string, std::string> itemUses;
    std::map<std::string, stagekit::ModSystem> systems;
    bool operator==(const ModScripts&) const = default;
};

struct ModFiles {
    std::map<std::string, stagekit::Bytes> overrides;
    std::map<std::string, stagekit::Bytes> sounds;
    std::map<std::uint32_t, stagekit::Bytes> gameSounds;
    std::map<std::string, stagekit::Bytes> ownSounds;
    ModScripts scripts;
    std::string menu;
    std::string items;
    std::string missions;
    std::map<std::string, stagekit::Bytes> itemPictures;
    bool operator==(const ModFiles&) const = default;
};

}  // namespace stageforge
