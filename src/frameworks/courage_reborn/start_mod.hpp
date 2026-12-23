#pragma once

#include <filesystem>
#include <string>

#include "play/framework.hpp"

namespace stageforge::courage {

inline constexpr std::string_view kStartMod = "StageforgeStart";

[[nodiscard]] std::string startScript(const std::string& stage, const StartPoint& start);
void writeStartMod(const std::string& stage, const StartPoint& start,
                   const std::filesystem::path& mods);

}  // namespace stageforge::courage
