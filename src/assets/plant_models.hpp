#pragma once

#include "assets/actor_models.hpp"
#include "scene/plants.hpp"

namespace stageforge {

[[nodiscard]] ActorData loadPlant(stagekit::GameData& game, Plant plant);

}  // namespace stageforge
