#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "assets/actor_models.hpp"
#include "stagekit/plugin/asset.hpp"

namespace stageforge {

enum class Steps : std::uint8_t { Finest, All };

[[nodiscard]] ActorData propData(std::string key, const stagekit::ModelAsset& model,
                                 Steps steps = Steps::Finest, std::size_t firstStep = 0);

}  // namespace stageforge
