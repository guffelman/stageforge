#pragma once

#include <filesystem>

#include "scene/scene.hpp"
#include "scene/swaps.hpp"

namespace stageforge {

inline constexpr std::string_view kProjectFile = "stage.json";

struct Project {
    Change change;
    Swaps swaps;
};

void saveProject(const Scene& original, const Scene& scene, const Swaps& swaps,
                 const std::filesystem::path& file);
[[nodiscard]] Project loadProject(Scene& scene, const std::filesystem::path& file);
[[nodiscard]] Scene withChanges(Scene scene, const std::filesystem::path& folder);
[[nodiscard]] std::map<std::string, stagekit::Bytes> exportLayouts(const Scene& scene);

}  // namespace stageforge
