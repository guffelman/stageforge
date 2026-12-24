#pragma once

#include <nlohmann/json.hpp>
#include <vector>

#include "editor/editor.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json listFiles(const std::vector<GameFile>& files);
[[nodiscard]] nlohmann::json listItem(const Object& object, const Editor& editor);
[[nodiscard]] nlohmann::json details(const Object& object, const Editor& editor);

}  // namespace stageforge
