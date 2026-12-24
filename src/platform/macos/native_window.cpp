#include "platform/native_window.hpp"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_metal.h>

#include "stagekit/utility/error.hpp"

namespace stageforge {

stratus::Backend graphicsBackend() { return stratus::Backend::Metal; }

NativeWindow openNativeWindow(SDL_Window* window) {
    NativeWindow out;
    out.view = {SDL_Metal_CreateView(window), &SDL_Metal_DestroyView};
    if (out.view == nullptr) {
        stagekit::fail("graphics: {}", SDL_GetError());
    }
    out.handle = {stratus::WindowSystem::MetalLayer, nullptr, SDL_Metal_GetLayer(out.view.get())};
    return out;
}

}  // namespace stageforge
