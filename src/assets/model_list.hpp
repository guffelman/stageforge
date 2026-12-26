#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "courage/level/swaps.hpp"
#include "scene/level.hpp"
#include "stagekit/game/disc.hpp"

namespace stageforge {

[[nodiscard]] std::optional<std::vector<GameFile>> modelCatalogue(
    stagekit::Disc& disc, const std::function<bool()>& stopped);

}  // namespace stageforge
