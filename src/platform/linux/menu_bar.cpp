#include "platform/menu_bar.hpp"

namespace stageforge {

std::unique_ptr<IMenuBar> makeMenuBar(SDL_Window*, const std::vector<Menu>&, IMenuBar::Run) {
    return nullptr;
}

}  // namespace stageforge
