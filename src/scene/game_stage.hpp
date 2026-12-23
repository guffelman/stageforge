#pragma once

#include <map>
#include <string>
#include <vector>

#include "scene/scene.hpp"
#include "stagekit/game/disc.hpp"

namespace stageforge {

[[nodiscard]] std::vector<std::string> stageNames(const stagekit::Disc& disc);
[[nodiscard]] Scene openStage(stagekit::Disc& disc, const std::string& stage);
[[nodiscard]] std::map<unsigned, stagekit::Placement> roomOffsets(const Scene& scene);

}  // namespace stageforge
