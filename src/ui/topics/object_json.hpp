#pragma once

#include <nlohmann/json.hpp>
#include <string_view>
#include <vector>

#include "editor/editor.hpp"

namespace stageforge {

[[nodiscard]] std::string_view changeOf(const Object& object, const Document& document);
[[nodiscard]] nlohmann::json listFiles(const std::vector<GameFile>& files);
[[nodiscard]] nlohmann::json listItem(const Object& object, const Editor& editor);
[[nodiscard]] nlohmann::json details(const Object& object, const Editor& editor);

}  // namespace stageforge
