#pragma once

#include <nlohmann/json_fwd.hpp>
#include <vector>

#include "editor/editor.hpp"
#include "platform/menu.hpp"
#include "play/playtest.hpp"
#include "render/frame_pace.hpp"

namespace stageforge {

[[nodiscard]] std::vector<Menu> makeMenus(Editor& editor, const Playtest& playtest,
                                          const FramePace& pace);
[[nodiscard]] nlohmann::json menusMessage(const std::vector<Menu>& menus);
[[nodiscard]] nlohmann::json shortcutsMessage(const std::vector<Menu>& menus);

}  // namespace stageforge
