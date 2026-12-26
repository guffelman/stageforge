#pragma once

#include <nlohmann/json.hpp>

#include "stagekit/game/game_options.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json optionsJson(const stagekit::GameOptions& options);

}  // namespace stageforge
