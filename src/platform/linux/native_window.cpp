#include "platform/native_window.hpp"

#include <cstdint>
#include <string_view>

namespace stageforge {

stratus::Backend graphicsBackend() { return stratus::Backend::Vulkan; }

NativeWindow openNativeWindow(SDL_Window* window) {
    const SDL_PropertiesID properties = SDL_GetWindowProperties(window);
    const auto pointer = [&](const char* name) {
        return SDL_GetPointerProperty(properties, name, nullptr);
    };
    NativeWindow out;
    if (std::string_view(SDL_GetCurrentVideoDriver()) == "wayland") {
        out.handle = {stratus::WindowSystem::Wayland,
                      pointer(SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER),
                      pointer(SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER)};
        return out;
    }
    const auto id = static_cast<std::uintptr_t>(
        SDL_GetNumberProperty(properties, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));
    out.handle = {stratus::WindowSystem::Xlib, pointer(SDL_PROP_WINDOW_X11_DISPLAY_POINTER),
                  reinterpret_cast<void*>(id)};
    return out;
}

}  // namespace stageforge
