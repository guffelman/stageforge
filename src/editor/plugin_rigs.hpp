#pragma once

#include <filesystem>
#include <string>

#include "courage/level/creature_files.hpp"
#include "scene/level.hpp"
#include "stagekit/framework/mod.hpp"

namespace stageforge {

void addPluginRigs(const std::filesystem::path& folder, const std::string& plugin,
                   level::CreatureCache& cache, stagekit::Mod& mod);

}  // namespace stageforge
