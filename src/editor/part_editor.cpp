#include "editor/part_editor.hpp"

#include <utility>

#include "stagekit/framework/mod_items.hpp"
#include "stagekit/framework/mod_menu.hpp"
#include "stagekit/framework/mod_missions.hpp"
#include "stagekit/stage/own_effects.hpp"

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

void PartEditor::setProject(const std::filesystem::path& root, json held) {
    root_ = root;
    held_ = std::move(held);
    saved_ = held_;
    ++revision_;
}

void PartEditor::save() {
    if (unsaved()) {
        writePart(part_, root_, held_);
        saved_ = held_;
    }
}

void PartEditor::edit(json held) {
    part_.check(held);
    held_ = std::move(held);
    ++revision_;
}

std::string PartEditor::file() const { return part_.isEmpty(held_) ? "" : held_.dump(2) + "\n"; }

}  // namespace stageforge
