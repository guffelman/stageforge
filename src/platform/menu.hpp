#pragma once

#include <SDL3/SDL.h>

#include <functional>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

namespace stageforge {

inline constexpr SDL_Keymod kCommandKeys = SDL_KMOD_CTRL | SDL_KMOD_GUI;

struct Shortcut {
    SDL_Keycode key = SDLK_UNKNOWN;
    bool command = false;
    bool shift = false;
    bool whileTyping = false;

    [[nodiscard]] bool matches(const SDL_KeyboardEvent& event) const;
    [[nodiscard]] std::string text() const;
};

struct MenuItem {
    std::string title;
    nlohmann::json command;
    std::optional<Shortcut> shortcut = std::nullopt;
    std::function<bool()> enabled = nullptr;
    std::function<bool()> checked = nullptr;

    [[nodiscard]] bool isLine() const { return title.empty(); }
    [[nodiscard]] bool isEnabled() const { return !enabled || enabled(); }
    [[nodiscard]] bool isChecked() const { return checked && checked(); }
};

struct Menu {
    std::string title;
    std::vector<MenuItem> items;
};

[[nodiscard]] const MenuItem* findShortcut(const std::vector<Menu>& menus,
                                           const SDL_KeyboardEvent& event);

}  // namespace stageforge
