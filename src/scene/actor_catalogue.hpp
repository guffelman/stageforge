#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "scene/scene.hpp"
#include "stagekit/game/disc.hpp"

namespace stageforge {

struct ActorEntry {
    Object sample;
    std::size_t uses = 0;
    std::vector<std::string> stages;
};

[[nodiscard]] std::vector<ActorEntry> knownActors();
// Nothing if it was stopped before the end.
[[nodiscard]] std::optional<std::vector<ActorEntry>> actorCatalogue(
    stagekit::Disc& disc, const std::function<bool()>& stopped);

}  // namespace stageforge
