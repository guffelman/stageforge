#pragma once

#include <filesystem>
#include <string>

#include "play/mod.hpp"

namespace stageforge::courage {

inline constexpr std::string_view kIdPrefix = "Stageforge";

[[nodiscard]] std::string luaString(const std::string& text);
[[nodiscard]] std::string modId(const Mod& mod);
[[nodiscard]] std::string manifest(const std::string& id, const std::string& name,
                                   const std::string& about);
[[nodiscard]] std::string mainScript(const Mod& mod);
void writeMod(const Mod& mod, const std::filesystem::path& folder);
void installMod(const std::filesystem::path& mod, const std::filesystem::path& mods);

}  // namespace stageforge::courage
