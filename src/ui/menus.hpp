#pragma once

#include <vector>

#include "editor/editor.hpp"
#include "play/playtest.hpp"
#include "ui/menu.hpp"

namespace stageforge {

[[nodiscard]] std::vector<Menu> makeMenus(Editor& editor, const Playtest& playtest);

}  // namespace stageforge
