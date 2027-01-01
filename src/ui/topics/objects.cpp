#include "scene/building.hpp"
#include "scene/level.hpp"
#include "ui/topics/topics.hpp"

#include <format>
#include <utility>

#include "courage/level/exit_json.hpp"
#include "courage/level/exits.hpp"
#include "courage/level/layout_patch.hpp"
#include "courage/level/light_json.hpp"
#include "scene/object_kind.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/json_numbers.hpp"
#include "ui/topics/object_json.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

Object readEdit(Object object, const json& in, const Document& document) {
    const Scene& scene = document.scene();
    object.name = in.value("name", object.name);
    if (!nameFits(object)) {
        stagekit::fail("a name in the game has 1 to 7 letters");
    }
    if (in.contains("params")) {
        const auto row = exitRow(object);
        object.params = stagekit::readParams(in.at("params"));
        if (exitRow(object) != row) {
            readDestination(object, scene);
        }
    }
    if (in.contains("exit") && canLead(object)) {
        object.exit = level::readExit(in.at("exit"));
    }
    if (in.contains("position")) {
        const stagekit::Vec3 position = stagekit::readVec3(in.at("position"));
        object.position = document.place()
                              ? document.place()->inScene(document.place()->axes.read(position))
                              : position;
    }
    if (in.contains("scale")) {
        object.scale = fitScale(object, stagekit::readVec3(in.at("scale")));
    }
    if (in.contains("angle")) {
        object.angle = stagekit::readAngle(in.at("angle"));
    }
    object.use = level::readUse(in.value("use", nameOf(object.use)));
    if (in.contains("lamp") && object.lamp) {
        object.lamp = level::readLamp(in.at("lamp"));
    }
    if (in.contains("flame")) {
        object.flame = level::readFlame(in.at("flame"));
    }
    object.loops = in.value("loops", object.loops);
    if (in.contains("light") && object.light) {
        if (StageLight light = level::readLight(in.at("light")); light != *object.light) {
            object.light = std::make_shared<const StageLight>(std::move(light));
        }
    }
    return object;
}

std::vector<Object> withStandIns(Object after, const Editor& editor) {
    std::vector<Object> out{std::move(after)};
    const std::vector<const Object*> picked = editor.selection().objects();
    const Object* main = editor.world().isOpen() && picked.size() > 1 ? mainOf(picked) : nullptr;
    if (main == nullptr || main->id != out.front().id) {
        return out;
    }
    for (const Object* piece : picked) {
        if (piece != main) {
            out.push_back(carriedAlong(*piece, *main, out.front()));
        }
    }
    return out;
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
    if (editor.world().isOpen()) {
        return {{"type", "scene"},
                {"stage", editor.scene().stage()},
                {"objects", json::array()},
                {"removed", json::array()},
                {"gone", json::array()}};
    }
    json objects = json::array();
    json gone = json::array();
    for (const auto& [id, object] : editor.scene().objects()) {
        const Object* before =
            object.isStockProp() ? editor.document().original().find(id) : nullptr;
        if (before != nullptr && *before == object) {
            continue;
        }
        json& list = editor.view().hidden().contains(id) ? gone : objects;
        list.push_back(listItem(object, editor));
    }
    json removed = json::array();
    if (!editor.document().isCustom()) {
        for (const auto& [id, object] : editor.document().original().objects()) {
            if (editor.scene().find(id) == nullptr) {
                removed.push_back(listItem(object, editor));
            }
        }
    }
    return {{"type", "scene"},
            {"stage", editor.scene().stage()},
            {"objects", std::move(objects)},
            {"removed", std::move(removed)},
            {"gone", std::move(gone)}};
}

json propsMessage(const std::shared_ptr<const OpenPlace>& place) {
    json kinds = json::array();
    if (place != nullptr) {
        for (const auto& [model, uses, readable] : place->kinds) {
            const auto size = place->sizes.find(model);
            const stagekit::Vec3 meters = size != place->sizes.end()
                                              ? size->second.size() * (1 / kUnitsPerMeter)
                                              : stagekit::Vec3{};
            kinds.push_back({{"model", model},
                             {"uses", uses},
                             {"readable", readable},
                             {"size", {meters.x, meters.y, meters.z}}});
        }
    }
    return {{"type", "props"}, {"props", std::move(kinds)}};
}

json camerasMessage(const Editor& editor) {
    json cameras = json::array();
    if (editor.document().customStage() != nullptr) {
        for (const auto& [name, title, use] : stagekit::kStageCameras) {
            cameras.push_back({{"name", name}, {"title", title}, {"use", use}});
        }
    }
    return {{"type", "cameras"}, {"cameras", std::move(cameras)}};
}

json watersMessage(const Editor& editor) {
    json waters = json::array();
    if (const auto stage = editor.document().customStage()) {
        for (const auto& [position, depth] : stage->waters) {
            const auto water =
                std::ranges::find_if(editor.scene().objects(), [&](const auto& entry) {
                    const Object& object = entry.second;
                    return object.use == ModelUse::Water && object.position == position;
                });
            if (water != editor.scene().objects().end()) {
                waters.push_back({{"object", water->first},
                                  {"deepest", depth.deepest},
                                  {"canSwim", depth.canSwim()},
                                  {"hasWayOut", depth.hasWayOut}});
            }
        }
    }
    return {{"type", "waters"}, {"waters", std::move(waters)}};
}

json creaturesMessage(const CreatureChecks& checks) {
    json problems = json::array();
    json clips = json::array();
    for (const auto& [object, report] : checks.reports()) {
        for (const std::string& text : report.problems) {
            problems.push_back({{"object", object}, {"text", text}});
        }
        clips.push_back({{"object", object}, {"names", report.clips}});
    }
    return {{"type", "creatures"}, {"problems", std::move(problems)}, {"clips", std::move(clips)}};
}

json buildingsMessage(const Document& document) {
    json out = json::array();
    if (document.place() != nullptr) {
        for (const Building& building : buildingsOf(document.original(), *document.place())) {
            const stagekit::Vec3 size = building.bounds.size() * (1 / kUnitsPerMeter);
            const Object* part = document.original().find(building.id);
            out.push_back({{"id", building.id},
                           {"model", part->model},
                           {"parts", building.parts},
                           {"size", {size.x, size.y, size.z}}});
        }
    }
    return {{"type", "buildings"}, {"buildings", std::move(out)}};
}

}  // namespace

void addObjects(const UiPorts& ui, Editor& editor) {
    ui.commands.add("select", [&](const json& in) {
        if (in.value("add", false)) {
            editor.selection().toggle(in.at("id").get<ObjectId>());
            return;
        }
        const auto id = in.at("id").get<ObjectId>();
        editor.navigator().reveal(id);
        if (editor.document().place() != nullptr && editor.scene().find(id) != nullptr) {
            editor.selection().set(editor.objects().partsOf(id, editor.handles().picksWhole()));
        }
        if (in.value("frame", false)) {
            editor.navigator().frameSelected();
        }
    });
    ui.commands.add("edit", [&](const json& in) {
        const Object* object = editor.scene().find(in.at("id").get<ObjectId>());
        if (object != nullptr) {
            const std::vector<Object> after =
                withStandIns(readEdit(*object, in, editor.document()), editor);
            if (in.value("preview", false)) {
                editor.document().preview(after);
            } else {
                editor.document().edit(after);
            }
        }
    });
    ui.commands.add("add", [&](const json& in) {
        editor.tools().add(editor.catalogue().actor(in.at("name").get<std::string>()));
    });
    ui.commands.add("addProp", [&](const json& in) {
        editor.tools().addProp(in.at("model").get<std::string>());
    });
    ui.commands.add("addShape", [&](const json& in) {
        editor.tools().addShape(findShape(in.at("shape").get<std::string>()));
        ui.feed.show("view");
    });
    ui.commands.add("addEffect", [&](const json& in) {
        editor.tools().addEffect(in.at("number").get<unsigned>());
    });
    ui.commands.add("addReady", [&](const json& in) {
        editor.tools().addReady(in.at("name").get<std::string>());
    });
    ui.commands.add("connect", [&](const json& in) {
        editor.document().connect(in.at("id").get<ObjectId>(),
                                  in.at("sources").get<std::vector<ObjectId>>());
    });
    ui.commands.add("editInBlender", [&](const json& in) {
        if (const Object* object = editor.scene().find(in.at("id").get<ObjectId>())) {
            editor.document().openInBlender(*object);
            ui.feed.say("Opening Blender...");
        }
    });
    ui.commands.add("newModel", [&](const json&) {
        editor.tools().addShape(findShape("block"));
        editor.document().openInBlender(*editor.selection().object());
        ui.feed.show("view");
        ui.feed.say("Opening Blender...");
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
    ui.commands.add("putBack", [&](const json& in) {
        editor.document().putBack(in.at("ids").get<std::vector<ObjectId>>());
    });
    ui.commands.add("duplicate", [&](const json&) { editor.tools().duplicate(); });
    ui.commands.add("deselect", [&](const json&) {
        editor.setMode(Mode::Edit);
        editor.selection().clear();
    });
    ui.commands.add("selectAll", [&](const json&) { editor.tools().selectAll(); });
    ui.commands.add("copy", [&](const json&) { editor.tools().copy(); });
    ui.commands.add("paste", [&](const json&) { editor.tools().paste(); });
    ui.commands.add("frame", [&](const json&) { editor.navigator().frameSelected(); });
    const auto say = [&](std::string_view done, const std::string& title) {
        if (!title.empty()) {
            ui.feed.say(std::format("{} a change to {}", done, title));
        }
    };
    ui.commands.add("undo", [&, say](const json&) { say("Undid", editor.document().undo()); });
    ui.commands.add("redo", [&, say](const json&) { say("Redid", editor.document().redo()); });
    ui.feed.watch([&] { return editor.catalogue().revision(); },
                  [&] { return actorsMessage(editor); });
    ui.feed.watch(
        [&editor, shown = std::tuple(0U, 0U, 0U)]() mutable {
            if (!editor.document().previewing()) {
                shown = {editor.document().revision(), editor.view().revision(),
                         editor.document().effects().revision()};
            }
            return shown;
        },
        [&] { return sceneMessage(editor); });
    ui.feed.watch([&] { return editor.document().place(); },
                  [&] { return propsMessage(editor.document().place()); });
    ui.feed.watch([&] { return editor.document().place(); },
                  [&] { return buildingsMessage(editor.document()); });
    ui.feed.watch([&] { return editor.document().customStage(); },
                  [&] { return watersMessage(editor); });
    ui.feed.watch([&] { return editor.document().customStage() != nullptr; },
                  [&] { return camerasMessage(editor); });
    ui.feed.watch([&] { return editor.document().creatureChecks().revision(); },
                  [&] { return creaturesMessage(editor.document().creatureChecks()); });
    ui.feed.watch(
        [&] { return editor.document().stageProblems(); },
        [&] { return json{{"type", "unbuilt"}, {"problems", editor.document().stageProblems()}}; });
}

}  // namespace stageforge
