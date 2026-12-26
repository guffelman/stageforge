#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "scene/level.hpp"
#include "stagekit/game/disc.hpp"

namespace stageforge {

struct ActorEntry {
    Object sample;
    std::size_t uses = 0;
};

[[nodiscard]] std::vector<ActorEntry> knownActors();
[[nodiscard]] std::optional<std::vector<ActorEntry>> actorCatalogue(
    stagekit::Disc& disc, const std::function<bool()>& stopped);

}  // namespace stageforge
