#pragma once

#include <filesystem>
#include <string>

#include "assets/custom_model.hpp"
#include "scene/land.hpp"
#include "stagekit/game/game_data.hpp"

namespace stageforge {

[[nodiscard]] stagekit::Look readPaints(const std::filesystem::path& file);
[[nodiscard]] CustomModel landModel(const Land& land, const stagekit::Look& paints,
                                    const std::string& model);

}  // namespace stageforge
