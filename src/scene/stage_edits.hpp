#pragma once

#include <filesystem>

#include "scene/scene.hpp"
#include "scene/scripts.hpp"
#include "scene/swaps.hpp"

namespace stageforge {

inline constexpr std::string_view kStageEditsFile = "stage.json";

struct StageEdits {
    Change change;
    Swaps swaps;
};

void writeStageEdits(const Scene& original, const Scene& scene, const Swaps& swaps,
                     const std::filesystem::path& file);
[[nodiscard]] StageEdits readStageEdits(Scene& scene, const std::filesystem::path& file);
[[nodiscard]] std::vector<stagekit::ScriptPlace> readScriptPlaces(
    const std::filesystem::path& file);
[[nodiscard]] Scene withChanges(Scene scene, const std::filesystem::path& folder);
[[nodiscard]] std::map<std::string, stagekit::Bytes> exportLayouts(const Scene& scene);

}  // namespace stageforge
