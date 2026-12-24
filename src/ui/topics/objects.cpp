#include "ui/topics/topics.hpp"

#include <utility>

#include "scene/exit_json.hpp"
#include "scene/exits.hpp"
#include "scene/layout_patch.hpp"
#include "scene/light_json.hpp"
#include "scene/object_kind.hpp"
#include "stagekit/utility/error.hpp"
#include "ui/topics/object_json.hpp"
#include "utility/json_numbers.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

Object readEdit(Object object, const json& in, const Scene& scene) {
    object.name = in.value("name", object.name);
    if (!nameFits(object)) {
        stagekit::fail("a name in the game has 1 to 7 letters");
    }
    if (in.contains("params")) {
        const auto row = exitRow(object);
        object.params = readParams(in.at("params"));
        if (exitRow(object) != row) {
            readDestination(object, scene);
        }
    }
    if (in.contains("exit") && canLead(object)) {
        object.exit = readExit(in.at("exit"));
    }
    if (in.contains("position")) {
        object.position = readVec3(in.at("position"));
    }
    if (in.contains("scale")) {
        object.scale = fitScale(object, readVec3(in.at("scale")));
    }
    if (in.contains("angle")) {
        object.angle = readAngle(in.at("angle"));
    }
    object.use = readUse(in.value("use", nameOf(object.use)));
    if (in.contains("light") && object.light) {
        if (StageLight light = readLight(in.at("light")); light != *object.light) {
            object.light = std::make_shared<const StageLight>(std::move(light));
        }
    }
    return object;
}

json actorsMessage(const Editor& editor) {
    json items = json::array();
    for (const ActorEntry& entry : editor.catalogue().actors()) {
        items.push_back({{"name", entry.sample.name},
                         {"kind", nameOf(kindOf(entry.sample))},
                         {"models", listFiles(editor.view().modelFiles(entry.sample))},
                         {"uses", entry.uses}});
    }
    return {{"type", "actors"}, {"actors", std::move(items)}};
}

json sceneMessage(const Editor& editor) {
    json objects = json::array();
    for (const auto& [id, object] : editor.scene().objects()) {
        if (!editor.view().hidden().contains(id)) {
            objects.push_back(listItem(object, editor));
        }
    }
    return {{"type", "scene"}, {"stage", editor.scene().stage()}, {"objects", std::move(objects)}};
}

}  // namespace

void addObjects(const UiPorts& ui, Editor& editor) {
    ui.commands.add("select", [&](const json& in) {
        if (in.value("add", false)) {
            editor.selection().toggle(in.at("id").get<ObjectId>());
            return;
        }
        editor.navigator().reveal(in.at("id").get<ObjectId>());
        if (in.value("frame", false)) {
            editor.navigator().frameSelected();
        }
    });
    ui.commands.add("edit", [&](const json& in) {
        if (const Object* object = editor.scene().find(in.at("id").get<ObjectId>())) {
            const Object after = readEdit(*object, in, editor.scene());
            if (in.value("preview", false)) {
                editor.document().preview({after});
            } else {
                editor.document().edit({after});
            }
        }
    });
    ui.commands.add("add", [&](const json& in) {
        editor.tools().add(editor.catalogue().actor(in.at("name").get<std::string>()));
    });
    ui.commands.add("addShape", [&](const json& in) {
        editor.tools().addShape(findShape(in.at("shape").get<std::string>()));
    });
    ui.commands.add("tool", [&](const json& in) {
        editor.setMode(Mode::Edit);
        editor.handles().setTool(readTool(in.at("tool").get<std::string>()));
    });
    ui.commands.add("snap", [&](const json& in) {
        editor.handles().setSnapping(in.value("on", !editor.handles().snapping()));
    });
    ui.commands.add("ground", [&](const json&) { editor.tools().dropToGround(); });
    ui.commands.add("remove", [&](const json&) { editor.tools().remove(); });
    ui.commands.add("duplicate", [&](const json&) { editor.tools().duplicate(); });
    ui.commands.add("deselect", [&](const json&) {
        editor.setMode(Mode::Edit);
        editor.selection().clear();
    });
    ui.commands.add("selectAll", [&](const json&) { editor.tools().selectAll(); });
    ui.commands.add("copy", [&](const json&) { editor.tools().copy(); });
    ui.commands.add("paste", [&](const json&) { editor.tools().paste(); });
    ui.commands.add("frame", [&](const json&) { editor.navigator().frameSelected(); });
    ui.commands.add("undo", [&](const json&) { editor.document().undo(); });
    ui.commands.add("redo", [&](const json&) { editor.document().redo(); });
    ui.feed.watch([&] { return editor.catalogue().revision(); },
                  [&] { return actorsMessage(editor); });
    ui.feed.watch(
        [&editor, shown = std::pair(0U, 0U)]() mutable {
            if (!editor.document().previewing()) {
                shown = {editor.document().revision(), editor.view().revision()};
            }
            return shown;
        },
        [&] { return sceneMessage(editor); });
}

}  // namespace stageforge
