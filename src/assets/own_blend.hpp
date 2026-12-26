#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "assets/custom_model.hpp"
#include "stagekit/export/character.hpp"

namespace stageforge {

struct Surroundings {
    Object center;
    std::vector<Object> neighbours;
    std::optional<unsigned> room;
};

[[nodiscard]] std::string ownBlend(const std::filesystem::path& folder, const std::string& model,
                                   ModelCache& cache);
[[nodiscard]] std::vector<stagekit::PlacedModel> modelsAround(const std::filesystem::path& folder,
                                                              const Surroundings& around,
                                                              ModelCache& cache);

}  // namespace stageforge
