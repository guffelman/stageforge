#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "scene/swaps.hpp"
#include "stagekit/game/disc.hpp"

namespace stageforge {

// Nothing if it was stopped before the end.
[[nodiscard]] std::optional<std::vector<GameFile>> modelCatalogue(
    stagekit::Disc& disc, const std::function<bool()>& stopped);

}  // namespace stageforge
