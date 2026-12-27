#include "ui/session.hpp"

#include "scene/level.hpp"

#include <nlohmann/json.hpp>
#include <utility>

namespace stageforge {

using nlohmann::json;
namespace fs = std::filesystem;

void Session::use(level::Project project) {
    editor_.openProject(std::move(project));
    playtest_.setProject(editor_.document().project().playFolder());
    editor_.document().useGame(playtest_.chosenGame());
    asking_ = false;
    feed_.send({{"type", "recent"}, {"projects", nullptr}, {"first", false}});
    noteRecent();
    restoresTab_ = true;
    feed_.setLoading(false);
    tellProblems();
    if (editor_.openLast()) {
        feed_.setLoading(true);
    } else {
        feed_.place("game/stages");
    }
}

void Session::useGame(const std::string& id) {
    editor_.useGame(playtest_.game(id));
    feed_.setLoading(false);
    playtest_.chooseGame(id);
    tellProblems();
}

void Session::noteRecent() {
    const level::Project& project = editor_.document().project();
    recent_.note(project.root(), project.file());
}

void Session::createProject(const fs::path& path) {
    use(editor_.document().project().create(path));
    editor_.document().addDefaultPlugins();
}

void Session::openProject(const fs::path& path) { use(editor_.document().project().at(path)); }

void Session::copyProject(const fs::path& path) {
    editor_.keepView();
    use(editor_.document().project().copyTo(path));
}

void Session::editProject(const json& in) {
    stagekit::ModInfo mod = editor_.document().project().info().mod;
    mod.name = in.value("name", mod.name);
    mod.author = in.value("author", mod.author);
    mod.version = in.value("version", mod.version);
    editor_.document().setMod(mod);
    noteRecent();
}

void Session::leaveOut() {
    const std::string stage = editor_.scene().stage();
    editor_.document().leaveOut();
    feed_.say(stage + " is out of the mod until you save it again. Its files are still here");
}

void Session::save() {
    liveMod_.save();
    editor_.keepView();
    noteRecent();
    const Document& document = editor_.document();
    const fs::path made = document.place() != nullptr ? document.mapFolder() : document.modFolder();
    feed_.say("Saved, your changes are in " + made.string());
}

void Session::exportMod(const fs::path& file) {
    const stagekit::IGame& game = playtest_.chosenGame();
    const stagekit::IModBuilder& builder = stagekit::required(game.mods(), game);
    const std::string type = "." + builder.modFileType();
    fs::path target = file;
    if (target.extension() != type) {
        target += type;
    }
    builder.packMod(editor_.document().modFolder(), target);
    feed_.say("Exported " + target.string());
}

void Session::quit(const json& in) {
    quitting_ = mayStopGame(in);
    if (quitting_) {
        editor_.keepView();
    }
}

bool Session::mayLeave(const json& in) {
    if (!editor_.document().unsaved()) {
        return true;
    }
    const auto wanted = in.find("save");
    if (wanted == in.end()) {
        feed_.confirm(in, "unsaved");
        return false;
    }
    if (wanted->get<bool>()) {
        save();
    }
    return true;
}

bool Session::mayStopGame(const json& in) {
    if (!playtest_.game().running() || in.value("sure", false)) {
        return true;
    }
    feed_.confirm(in, "running");
    return false;
}

void Session::showRecent() const {
    json projects = json::array();
    for (const fs::path& path : recent_.paths()) {
        projects.push_back(
            {{"name", path.stem().string()}, {"path", path.string()}, {"there", fs::exists(path)}});
    }
    feed_.send({{"type", "recent"}, {"projects", std::move(projects)}, {"first", asking_}});
}

void Session::start() {
    stage_.clear();
    feed_.start();
    if (asking_) {
        showRecent();
    }
}

void Session::showStage() {
    if (stage_ == editor_.scene().stage()) {
        return;
    }
    stage_ = editor_.scene().stage();
    if (editor_.document().isOpen()) {
        const std::string kept = editor_.views().tab();
        const bool restores = std::exchange(restoresTab_, false);
        if (restores && !kept.empty()) {
            feed_.place(kept);
        } else if (kept.empty() || kept.starts_with("game/stages")) {
            feed_.place("game/basics");
        }
    }
}

void Session::tellProblems() {
    for (const std::string& problem :
         {editor_.shelf().library().problem(), editor_.views().problem(), playtest_.missingGame(),
          playtest_.gameProblem()}) {
        if (!problem.empty()) {
            feed_.say(problem, true);
        }
    }
}

}  // namespace stageforge
