#include "scene/level.hpp"
#include "ui/topics/topics.hpp"

#include "stagekit/plugin/plugin_store.hpp"
#include "ui/open_file.hpp"
#include "ui/session.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;
using Dialog = FileChoice::Dialog;

constexpr const char* kProjects = "Projects";
constexpr const char* kProjectType = "stageforge";
const FileChoice kProject{"project", Dialog::OpenOne, kProjects, kProjectType};
const FileChoice kProjectFolder{"projectFolder", Dialog::OpenFolder};
const FileChoice kNewProject{"newProject", Dialog::Save, kProjects, kProjectType};
const FileChoice kProjectCopy{"projectCopy", Dialog::Save, kProjects, kProjectType};

json projectMessage(const level::Project& project) {
    const stagekit::ModInfo& mod = project.info().mod;
    return {{"type", "project"},
            {"name", mod.name},
            {"id", mod.id},
            {"author", mod.author},
            {"version", mod.version},
            {"folder", project.root().string()},
            {"stages", project.info().stages}};
}

json stagesMessage(const Catalogue& catalogue) {
    json places = json::array();
    for (const PlaceEntry& place : catalogue.places()) {
        places.push_back({{"stage", place.stage},
                          {"title", place.title},
                          {"objects", place.objects},
                          {"inWorld", place.isInWorld},
                          {"group", place.group}});
    }
    return {{"type", "stages"},
            {"names", catalogue.stages()},
            {"own", catalogue.customStages()},
            {"places", std::move(places)}};
}

void followExit(const UiPorts& ui, Editor& editor, Session& session, const json& in) {
    const Object* object = editor.selection().object();
    if (object == nullptr || !object->exit) {
        return;
    }
    const stagekit::ExitRecord exit = *object->exit;
    const bool leaves = exit.stage != editor.scene().stage();
    if (leaves && !session.mayLeave(in)) {
        return;
    }
    editor.follow(exit);
    ui.feed.setLoading(leaves);
}

void addLeaving(const UiPorts& ui, Session& session, const std::string& name, Commands::Action go) {
    ui.commands.add(name, [&session, go = std::move(go)](const json& in) {
        if (session.mayLeave(in)) {
            go(in);
        }
    });
}

void addSwitch(const UiPorts& ui, Playtest& playtest, Session& session, const char* name,
               Commands::Action go) {
    addLeaving(ui, session, name, [&, go = std::move(go)](const json& in) {
        if (session.mayStopGame(in)) {
            playtest.stop();
            go(in);
        }
    });
}

void addPick(const UiPorts& ui, const char* name, const FileChoice& choice, const char* command) {
    ui.commands.add(name, [&, command](const json& in) {
        ui.picker.pick(choice, [&, command, in](const fs::path& file) {
            json out = in;
            out["type"] = command;
            out["path"] = file.string();
            ui.commands.perform(out);
        });
    });
}

}  // namespace

void addProjects(const UiPorts& ui, Editor& editor, Playtest& playtest, Session& session) {
    addSwitch(ui, playtest, session, "openProject", [&](const json& in) {
        session.openProject(in.at("path").get<std::string>(), in.value("module", ""));
    });
    addSwitch(ui, playtest, session, "createProject", [&](const json& in) {
        session.createProject(in.at("path").get<std::string>(),
                              in.value("module", playtest.chosenGame().id()));
    });
    addSwitch(ui, playtest, session, "copyProject",
              [&](const json& in) { session.copyProject(in.at("path").get<std::string>()); });
    addPick(ui, "newProject", kNewProject, "createProject");
    addPick(ui, "chooseProject", kProject, "openProject");
    addPick(ui, "chooseProjectFolder", kProjectFolder, "openProject");
    addPick(ui, "saveProjectAs", kProjectCopy, "copyProject");
    addLeaving(ui, session, "exportMod", [&](const json&) {
        const FileChoice choice{
            "exportMod", Dialog::Save, "Mods",
            stagekit::required(playtest.chosenGame().mods(), playtest.chosenGame()).modFileType()};
        ui.picker.pick(choice, [&](const fs::path& file) { session.exportMod(file); });
    });
    ui.commands.add("recentProjects",
                    [&](const json&) { session.showStart(Session::StartStep::Projects); });
    ui.commands.add("chooseModule",
                    [&](const json&) { session.showStart(Session::StartStep::Modules); });
    ui.commands.add("allowPlugin", [&](const json& in) {
        session.allowPlugin(in.at("plugin").get<std::string>());
    });
    ui.commands.add("showModules", [&](const json&) { openFolder(stagekit::pluginsFolder()); });
    ui.commands.add("closeStart", [&](const json&) { session.closeStart(); });
    ui.commands.add("editProject", [&](const json& in) { session.editProject(in); });
    ui.commands.add("showProject",
                    [&](const json&) { openFolder(editor.document().project().root()); });
    ui.commands.add("showMod", [&](const json&) { openFolder(editor.document().modFolder()); });
    ui.commands.add("leaveOut", [&](const json&) { session.leaveOut(); });
    ui.commands.add("save", [&](const json&) { session.save(); });
    addLeaving(ui, session, "quit", [&](const json& in) { session.quit(in); });
    ui.commands.add("lookAgain", [&](const json&) { session.tryAgain(); });
    ui.feed.watch([&] { return session.modulesRevision(); }, [&] { return session.modules(); });
    ui.feed.watch([&] { return projectMessage(editor.document().project()); });
}

void addStages(const UiPorts& ui, Editor& editor, Session& session) {
    addLeaving(ui, session, "open", [&](const json& in) {
        editor.open(in.at("stage").get<std::string>());
        ui.feed.show("view");
        ui.feed.setLoading(true);
    });
    addLeaving(ui, session, "create", [&](const json&) {
        editor.create();
        ui.feed.show("view");
        ui.feed.setLoading(true);
    });
    ui.commands.add("follow", [&](const json& in) { followExit(ui, editor, session, in); });
    ui.feed.watch([&] { return editor.catalogue().revision(); },
                  [&] { return stagesMessage(editor.catalogue()); });
    ui.feed.always([&] { session.showStage(); });
}

}  // namespace stageforge
