#pragma once

#include <SDL3/SDL_video.h>

#include <memory>

#include "stratus/stratus.h"

namespace stageforge {

struct NativeWindow {
    stratus::NativeWindow handle;
    std::unique_ptr<void, void (*)(void*)> view{nullptr, nullptr};
};

[[nodiscard]] stratus::Backend graphicsBackend();
[[nodiscard]] NativeWindow openNativeWindow(SDL_Window* window);

}  // namespace stageforge
