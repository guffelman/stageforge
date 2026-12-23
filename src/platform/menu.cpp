#include "platform/menu.hpp"

#include <algorithm>

namespace stageforge {

bool Shortcut::matches(const SDL_KeyboardEvent& event) const {
    const SDL_Keycode pressed = event.key == SDLK_BACKSPACE ? SDLK_DELETE : event.key;
    return pressed == key && ((event.mod & kCommandKeys) != 0) == command &&
           ((event.mod & SDL_KMOD_SHIFT) != 0) == shift;
}

std::string Shortcut::text() const {
    return std::string(command ? "Ctrl+" : "") + (shift ? "Shift+" : "") + SDL_GetKeyName(key);
}

const MenuItem* findShortcut(const std::vector<Menu>& menus, const SDL_KeyboardEvent& event) {
    const auto matches = [&](const MenuItem& item) {
        return item.shortcut && item.shortcut->matches(event);
    };
    for (const Menu& menu : menus) {
        if (const auto item = std::ranges::find_if(menu.items, matches); item != menu.items.end()) {
            return &*item;
        }
    }
    return nullptr;
}

}  // namespace stageforge
