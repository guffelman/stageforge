#pragma once

#include <filesystem>

#include "project/part_editor.hpp"

namespace stageforge {

void addPluginItems(const std::filesystem::path& plugin, const std::filesystem::path& root,
                    PartEditor& items);

}  // namespace stageforge
