#pragma once

#include <cstdint>

#include "stratus/stratus.h"

namespace stageforge {

struct Frame {
    stratus::CommandList* commands = nullptr;
    stratus::TextureHandle target;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

struct Area {
    float x = 0;
    float y = 0;
    float width = 1;
    float height = 1;

    [[nodiscard]] float aspect() const { return width / height; }
    [[nodiscard]] bool holds(float px, float py) const {
        return px >= x && px < x + width && py >= y && py < y + height;
    }
};

}  // namespace stageforge
