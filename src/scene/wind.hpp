#pragma once

#include "stagekit/formats/layout.hpp"

namespace stageforge {

struct Wind {
    float heading = 0;
    float strength = 0.3F;

    [[nodiscard]] static Wind of(const stagekit::Layout& room);
    [[nodiscard]] stagekit::Vec2 cloudDrift() const;
};

}  // namespace stageforge
