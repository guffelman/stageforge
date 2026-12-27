#pragma once

#include <cstddef>

#include "scene/level.hpp"
#include "scene/place.hpp"

namespace stageforge {

struct StockEdits {
    Change change;
    std::size_t lost = 0;
};

[[nodiscard]] stagekit::PlaceEdits editsBetween(const Scene& original, const Scene& now,
                                                const OpenPlace& open);
[[nodiscard]] StockEdits readStockEdits(const Scene& original, const stagekit::PlaceEdits& edits,
                                        const OpenPlace& open);

}  // namespace stageforge
