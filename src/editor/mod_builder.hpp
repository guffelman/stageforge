#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "stagekit/framework/mod.hpp"

namespace stageforge {

class Project;

[[nodiscard]] std::vector<std::string> exportedStages(const std::filesystem::path& root);
[[nodiscard]] bool isBuilt(const std::filesystem::path& stage);
void writeBuilt(const std::filesystem::path& stage,
                const std::map<std::string, stagekit::Bytes>& files);
void placeScripts(stagekit::StageMod& stage, const std::filesystem::path& folder,
                  std::vector<stagekit::ScriptPlace> placed);
[[nodiscard]] stagekit::Mod readMod(const Project& project);

}  // namespace stageforge
