#pragma once

#include <filesystem>
#include <vector>

#include "stagekit/plugin/worlds.hpp"

namespace stageforge {

struct SavedPlace : stagekit::PlaceEdits {
    std::vector<stagekit::PlacedObject> originals;
};

[[nodiscard]] SavedPlace readPlaceFile(const std::filesystem::path& file);
void writePlaceFile(const std::filesystem::path& file, const stagekit::PlaceEdits& edits,
                    const std::vector<stagekit::PlacedObject>& originals = {});

}  // namespace stageforge
