#pragma once

#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>
#include <vector>

#include "editor/editor.hpp"
#include "platform/menu.hpp"
#include "play/playtest.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json actorsMessage(const std::vector<ActorEntry>& actors);
[[nodiscard]] nlohmann::json arrivalsMessage(const ArrivalList& list);
[[nodiscard]] nlohmann::json clipsMessage(const Animations& animations, const std::string& key);
[[nodiscard]] nlohmann::json playMessage(const Playtest& playtest);
[[nodiscard]] nlohmann::json sceneMessage(const Editor& editor);
[[nodiscard]] nlohmann::json menusMessage(const std::vector<Menu>& menus);
[[nodiscard]] nlohmann::json piecesMessage(const PieceShelf& shelf);
[[nodiscard]] nlohmann::json stateMessage(Editor& editor);

[[nodiscard]] std::optional<unsigned> readNumber(const nlohmann::json& in);
void readBrush(const nlohmann::json& in, Brush& brush);
[[nodiscard]] Object readEdit(Object object, const nlohmann::json& in, const Scene& scene);

}  // namespace stageforge
