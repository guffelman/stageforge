#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "scene/level.hpp"
#include "stagekit/game/disc.hpp"
#include "stagekit/level/swaps.hpp"

namespace stageforge {

[[nodiscard]] std::optional<std::vector<GameFile>> modelCatalogue(
    stagekit::Disc& disc, const std::function<bool()>& stopped);

}  // namespace stageforge
