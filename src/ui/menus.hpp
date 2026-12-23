#pragma once

#include <vector>

#include "editor/editor.hpp"
#include "platform/menu.hpp"
#include "play/playtest.hpp"

namespace stageforge {

[[nodiscard]] std::vector<Menu> makeMenus(Editor& editor, const Playtest& playtest);

}  // namespace stageforge
