#pragma once

#include <filesystem>

#include "editor/sound_editor.hpp"

namespace stageforge {

void addPluginSounds(const std::filesystem::path& plugin, SoundEditor& sounds);

}  // namespace stageforge
