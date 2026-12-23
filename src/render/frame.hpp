#pragma once

#include <SDL3/SDL.h>

namespace stageforge {

struct Frame {
    SDL_GPUCommandBuffer* commands = nullptr;
    SDL_GPUTexture* target = nullptr;
    Uint32 width = 0;
    Uint32 height = 0;
};

struct Area {
    float x = 0;
    float y = 0;
    float width = 1;
    float height = 1;

    [[nodiscard]] float aspect() const { return width / height; }
};

}  // namespace stageforge
