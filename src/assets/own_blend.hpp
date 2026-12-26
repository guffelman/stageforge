#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "scene/level.hpp"
#include "stagekit/export/character.hpp"
#include "stagekit/level/custom_model.hpp"

namespace stageforge {

struct Surroundings {
    Object center;
    std::vector<Object> neighbours;
    std::optional<unsigned> room;
};

[[nodiscard]] std::string ownBlend(const std::filesystem::path& folder, const std::string& model,
                                   level::ModelCache& cache);
[[nodiscard]] std::vector<stagekit::PlacedModel> modelsAround(const std::filesystem::path& folder,
                                                              const Surroundings& around,
                                                              level::ModelCache& cache);

}  // namespace stageforge
