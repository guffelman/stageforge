#pragma once

#include <filesystem>

#include "stagekit/plugin/worlds.hpp"

namespace stageforge {

[[nodiscard]] stagekit::PlaceEdits readPlaceFile(const std::filesystem::path& file);
void writePlaceFile(const std::filesystem::path& file, const stagekit::PlaceEdits& edits);

}  // namespace stageforge
