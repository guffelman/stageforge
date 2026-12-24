#include "platform/native_window.hpp"

namespace stageforge {

stratus::Backend graphicsBackend() { return stratus::Backend::Vulkan; }

NativeWindow openNativeWindow(SDL_Window* window) {
    const SDL_PropertiesID properties = SDL_GetWindowProperties(window);
    NativeWindow out;
    out.handle = {
        stratus::WindowSystem::Win32,
        SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_INSTANCE_POINTER, nullptr),
        SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr)};
    return out;
}

}  // namespace stageforge
