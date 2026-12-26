#pragma once

#include <nlohmann/json.hpp>

#include "courage/port/game_options.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json optionsJson(const stagekit::GameOptions& options);

}  // namespace stageforge
