#pragma once

#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>
#include <vector>

#include "editor/editor.hpp"
#include "play/playtest.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json actorsMessage(const std::vector<ActorEntry>& actors);
[[nodiscard]] nlohmann::json clipsMessage(const Animations& animations, const std::string& key);
[[nodiscard]] nlohmann::json playMessage(const Playtest& playtest);
[[nodiscard]] nlohmann::json sceneMessage(const Scene& scene);
[[nodiscard]] nlohmann::json stateMessage(Editor& editor);

[[nodiscard]] std::optional<unsigned> readNumber(const nlohmann::json& in);
[[nodiscard]] Object readEdit(Object object, const nlohmann::json& in);

}  // namespace stageforge
