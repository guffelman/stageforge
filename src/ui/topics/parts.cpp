#include <string>

#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

void addPart(const UiPorts& ui, PartEditor& part, const std::string& command,
             const std::string& topic) {
    ui.commands.add(command, [&part, topic](const json& in) { part.edit(in.at(topic)); });
    ui.feed.watch([&part] { return part.revision(); },
                  [&part, topic] { return json{{"type", topic}, {topic, part.held()}}; });
}

}  // namespace

void addProjectParts(const UiPorts& ui, Editor& editor) {
    addPart(ui, editor.document().menu(), "editMenu", "menu");
    addPart(ui, editor.document().items(), "editItems", "items");
    addPart(ui, editor.document().missions(), "editMissions", "missions");
    addPart(ui, editor.document().cutscenes().part(), "editCutscenes", "cutscenes");
    addPart(ui, editor.document().effects().part(), "editEffects", "effects");
}

}  // namespace stageforge
