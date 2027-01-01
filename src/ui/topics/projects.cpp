#include "ui/topics/topics.hpp"

#include "courage/level/stage_file.hpp"
#include "scene/level.hpp"
#include "stagekit/plugin/plugin_store.hpp"
#include "stagekit/utility/error.hpp"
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
const FileChoice kDisc{"disc", Dialog::OpenOne, "Game discs", "iso;rvz;gcm;gcz;ciso;wbfs;wia"};

json projectMessage(const Document& document) {
    const level::Project& project = document.project();
    const stagekit::ModInfo& mod = project.info().mod;
    return {{"type", "project"},
            {"name", mod.name},
            {"id", mod.id},
            {"author", mod.author},
            {"version", mod.version},
            {"folder", project.root().string()},
            {"saved", project.isSaved()},
            {"outdated", document.needsBuild()},
            {"stages", project.info().stages}};
}

json titlesOf(const level::Project& project, const std::vector<std::string>& stages, UiFeed& feed) {
    json out = json::object();
    for (const std::string& stage : stages) {
        try {
            out[stage] = level::stageTitle(project.folder(stage));
        } catch (const std::exception& error) {
            feed.say(error.what(), true);
        }
    }
    return out;
}

json recoveryMessage(const Recovery::Kept* offer) {
    json kept = nullptr;
    if (offer != nullptr) {
        json changed = json::array();
        for (const auto& [name, state] : offer->changed) {
            changed.push_back(state ? name : name + " (removed)");
        }
        kept = {{"stage", offer->work.stage},
                {"script", offer->work.script},
                {"minutes", offer->age.count()},
                {"changed", std::move(changed)},
                {"aside", offer->aside.string()}};
    }
    return {{"type", "recovery"}, {"kept", std::move(kept)}};
}

json stagesMessage(const Editor& editor, UiFeed& feed) {
    const Catalogue& catalogue = editor.catalogue();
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
            {"titles", titlesOf(editor.document().project(), catalogue.customStages(), feed)},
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

void addPick(const UiPorts& ui, const char* name, const FileChoice& choice, const char* command,
             const FilePicker::Failed& failed = {}) {
    ui.commands.add(name, [&, command, failed](const json& in) {
        ui.picker.pick(
            choice,
            [&, command, in](const fs::path& file) {
                json out = in;
                out["type"] = command;
                out["path"] = file.string();
                ui.commands.perform(out);
            },
            failed);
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
    ui.commands.add("exportMod", [&](const json& in) {
        if (!session.mayExport(in)) {
            return;
        }
        if (!fs::exists(editor.document().modFolder())) {
            stagekit::fail("There is nothing to export yet. Change something and save it first");
        }
        session.requireBuilt();
        const FileChoice choice{
            "exportMod", Dialog::Save, "Mods",
            stagekit::required(playtest.chosenGame().mods(), playtest.chosenGame()).modFileType()};
        ui.picker.pick(choice, [&](const fs::path& file) { session.exportMod(file); });
    });
    ui.commands.add("recentProjects",
                    [&](const json&) { session.showStart(Session::StartStep::Projects); });
    ui.commands.add("chooseModule",
                    [&](const json&) { session.showStart(Session::StartStep::Modules); });
    addPick(ui, "chooseDisc", kDisc, "useDisc",
            [&](const std::string& problem) { session.noteDisc(problem); });
    ui.commands.add("useDisc",
                    [&](const json& in) { session.useDisc(in.at("path").get<std::string>()); });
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
    ui.feed.watch([&] { return projectMessage(editor.document()); });
    ui.feed.watch([&] { return session.disc(); });
}

void addRecovery(const UiPorts& ui, Session& session, const Recovery& recovery) {
    ui.commands.add("takeBack", [&](const json&) { session.takeBack(); });
    ui.commands.add("dropUnsaved", [&](const json&) { session.dropUnsaved(); });
    ui.feed.watch([&] { return recoveryMessage(recovery.offer()); });
}

void addStages(const UiPorts& ui, Editor& editor, Session& session) {
    addLeaving(ui, session, "open", [&](const json& in) {
        editor.open(in.at("stage").get<std::string>());
        ui.feed.show("view");
        ui.feed.setLoading(true);
    });
    addLeaving(ui, session, "create", [&](const json& in) {
        const auto title = in.find("title");
        if (title == in.end()) {
            ui.feed.confirm(in, "stageName");
            return;
        }
        editor.create(title->get<std::string>());
        ui.feed.show("view");
        ui.feed.setLoading(true);
    });
    ui.commands.add("showStages", [&](const json&) { ui.feed.send({{"type", "showStages"}}); });
    ui.commands.add("follow", [&](const json& in) { followExit(ui, editor, session, in); });
    ui.feed.watch([&] { return editor.catalogue().revision(); },
                  [&] { return stagesMessage(editor, ui.feed); });
    ui.feed.always([&] { session.showStage(); });
}

}  // namespace stageforge
