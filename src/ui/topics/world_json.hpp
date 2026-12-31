#pragma once

#include <nlohmann/json.hpp>
#include <string_view>

#include "editor/editor.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json rounded(const stagekit::Vec3& at);
[[nodiscard]] nlohmann::json kindToJson(const WorldCatalogue& catalogue, std::string_view model);
[[nodiscard]] nlohmann::json modelToJson(const Editor& editor, std::string_view model);

}  // namespace stageforge
