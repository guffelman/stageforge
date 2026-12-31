#pragma once

#include <optional>
#include <string>

#include "editor/world_desk.hpp"
#include "nlohmann/json.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json fileOrNull(std::optional<std::string> file);
[[nodiscard]] nlohmann::json markerRow(WorldDesk& desk, MarkerId marker);

}  // namespace stageforge
