#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "scene/level.hpp"
#include "scene/place.hpp"

namespace stageforge {

struct StockEdits {
    Change change;
    std::size_t lost = 0;
};

[[nodiscard]] std::string addedName(std::string_view prefix, ObjectId id);
[[nodiscard]] stagekit::PlaceEdits editsBetween(const Scene& original, const Scene& now,
                                                const OpenPlace& open,
                                                std::string_view addedPrefix = {});
[[nodiscard]] std::vector<stagekit::PlacedObject> originalsOf(const Scene& original,
                                                              const Scene& now);
[[nodiscard]] StockEdits readStockEdits(const Scene& original, const stagekit::PlaceEdits& edits,
                                        const OpenPlace& open);

}  // namespace stageforge
