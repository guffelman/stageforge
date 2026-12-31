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

    bool operator==(const Area&) const = default;
    [[nodiscard]] float aspect() const { return width / height; }
    [[nodiscard]] bool holds(float px, float py) const {
        return px >= x && px < x + width && py >= y && py < y + height;
    }
    [[nodiscard]] float across(float px) const { return (px - x) / width * 2 - 1; }
    [[nodiscard]] float up(float py) const { return 1 - (py - y) / height * 2; }
};

}  // namespace stageforge
