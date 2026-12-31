#pragma once

#include <string>

#include "assets/actor_models.hpp"
#include "stagekit/plugin/asset.hpp"

namespace stageforge {

[[nodiscard]] ActorData propData(std::string key, const stagekit::ModelAsset& model);

}  // namespace stageforge
