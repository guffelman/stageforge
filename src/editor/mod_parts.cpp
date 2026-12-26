#include "editor/mod_parts.hpp"

#include "courage/mod/mod_items.hpp"
#include "courage/mod/mod_menu.hpp"
#include "courage/mod/mod_missions.hpp"
#include "courage/stage/own_effects.hpp"

namespace stageforge {

using nlohmann::json;

const ProjectPart& menuPart() {
    static const ProjectPart menu{"menu",
                                  {{"title", ""}, {"pieces", json::array()}},
                                  [](const json& held) { stagekit::checkMenu(held.dump()); },
                                  [](const json& held) { return held.at("pieces").empty(); }};
    return menu;
}

const ProjectPart& itemsPart() {
    static const ProjectPart items{"items", json::array(),
                                   [](const json& held) { stagekit::checkItems(held.dump()); },
                                   [](const json& held) { return held.empty(); }};
    return items;
}

const ProjectPart& missionsPart() {
    static const ProjectPart missions{
        "missions", json::array(), [](const json& held) { stagekit::checkMissions(held.dump()); },
        [](const json& held) { return held.empty(); }};
    return missions;
}

const ProjectPart& effectsPart() {
    static const ProjectPart effects{
        "effects", json::array(), [](const json& held) { stagekit::checkOwnEffects(held.dump()); },
        [](const json& held) { return held.empty(); }};
    return effects;
}

}  // namespace stageforge
