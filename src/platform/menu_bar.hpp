#pragma once

#include <functional>
#include <memory>
#include <vector>

#include "platform/menu.hpp"

namespace stageforge {

class IMenuBar {
public:
    using Run = std::function<void(const MenuItem&)>;

    IMenuBar() = default;
    IMenuBar(const IMenuBar&) = delete;
    IMenuBar& operator=(const IMenuBar&) = delete;
    virtual ~IMenuBar() = default;
};

// Nothing where the system has no menu bar of its own, and the interface draws one.
[[nodiscard]] std::unique_ptr<IMenuBar> makeMenuBar(SDL_Window* window,
                                                    const std::vector<Menu>& menus,
                                                    IMenuBar::Run run);

}  // namespace stageforge
