#include "ui/session.hpp"

#include "editor/project_module.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/error.hpp"

#include <array>
#include <iostream>
#include <nlohmann/json.hpp>
#include <string_view>
#include <utility>

namespace stageforge {

using nlohmann::json;
namespace fs = std::filesystem;
namespace {

constexpr std::array<std::string_view, 5> kModuleStates{"ready", "missing", "needsConsent",
                                                        "needsRestart", "failed"};

json modulesList(const Modules& modules, const Playtest& playtest) {
    json out = json::array();
    for (const Module& module : modules.list()) {
        out.push_back({{"id", module.id},
                       {"plugin", module.plugin},
                       {"title", module.title},
                       {"about", module.about},
                       {"version", module.version},
                       {"state", kModuleStates[static_cast<std::size_t>(module.state)]},
                       {"reason", module.reason},
                       {"disc", playtest.hasGame(module.id) &&
                                    playtest.game(module.id).worlds() == nullptr}});
    }
    return out;
}

}  // namespace

void Session::use(level::Project project, const std::string& module) {
    const fs::path root = project.root();
    const auto before = lock_.held();
    lock_.open(root, [&] { editor_.openProject(std::move(project)); });
    editor_.document().afterWork([before] {});
    playtest_.setProject(editor_.document().project().playFolder());
    if (playtest_.chosenGame().id() != module) {
        playtest_.chooseGame(module);
    }
    editor_.document().useGame(playtest_.chosenGame());
    asking_ = false;
    asked_.reset();
    feed_.send({{"type", "start"}, {"open", false}});
    noteRecent();
    restoresTab_ = true;
    feed_.setLoading(false);
    recovery_.open();
    tellProblems();
    if (openLast()) {
        feed_.setLoading(true);
    } else {
        feed_.place("game/stages");
    }
}

bool Session::openLast() {
    try {
        return editor_.openLast();
    } catch (const std::exception& error) {
        feed_.say(error.what(), true);
        return false;
    }
}

void Session::useDisc(const fs::path& disc) {
    if (std::exchange(readsDisc_, true)) {
        stagekit::fail("wait until the other disc is read");
    }
    const fs::path chosen = fs::absolute(disc);
    feed_.say("Reading your game disc");
    editor_.useDisc(chosen,
                    [this, chosen, openings = editor_.openings()](const std::string& problem) {
                        readsDisc_ = false;
                        noteDisc(problem);
                        if (!problem.empty()) {
                            stagekit::fail("{}", problem);
                        }
                        finishDisc(chosen, openings);
                    });
}

void Session::finishDisc(const fs::path& disc, unsigned openings) {
    editor_.document().useNewDisc();
    const bool isUntouched = openings == editor_.openings();
    if (editor_.document().isOpen() ? editor_.openAgain() : isUntouched && !asking_ && openLast()) {
        feed_.setLoading(true);
    }
    playtest_.setDisc(disc);
    feed_.say("Your game disc is ready");
}

bool Session::needsDisc() const {
    const bool cannotOpen = !editor_.document().isOpen() && !editor_.hasDisc();
    return playtest_.needsDisc() || (playtest_.usesDisc() && cannotOpen);
}

json Session::disc() const {
    return {{"type", "disc"},
            {"there", editor_.hasDisc()},
            {"path", playtest_.disc().string()},
            {"problem", discProblem_},
            {"reading", readsDisc_}};
}

void Session::useGame(const std::string& id) {
    editor_.useGame(playtest_.game(id));
    feed_.setLoading(false);
    playtest_.chooseGame(id);
    editor_.document().setGame(id);
    noteRecent();
    tellProblems();
}

void Session::noteRecent() {
    const level::Project& project = editor_.document().project();
    recent_.note(project.root(), project.file());
    recent_.noteModule(playtest_.chosenGame().id());
}

void Session::createProject(const fs::path& path, const std::string& module) {
    (void)playtest_.game(module);
    use(editor_.document().project().create(path), module);
    editor_.document().setGame(module);
    editor_.document().addDefaultPlugins();
}

void Session::openProject(const fs::path& path, const std::string& module) {
    level::Project project = editor_.document().project().at(path);
    const std::string own = moduleOf(project);
    const std::string wanted = own.empty() ? module : own;
    if (!playtest_.hasGame(wanted)) {
        ask(project, own);
        return;
    }
    use(std::move(project), wanted);
    if (own.empty()) {
        editor_.document().setGame(wanted);
    }
}

void Session::ask(const level::Project& project, std::string module) {
    const fs::path& path = project.isSaved() ? project.file() : project.root();
    asked_ = Asked{path, project.info().mod.name, std::move(module)};
    showStart(StartStep::Modules);
}

void Session::requireModule() {
    const level::Project& project = editor_.document().project();
    if (const std::string own = moduleOf(project); !playtest_.hasGame(own)) {
        asking_ = true;
        ask(project, own);
    }
}

void Session::allowPlugin(const std::string& plugin) {
    modules_.allow(plugin);
    showStart(StartStep::Modules);
}

void Session::copyProject(const fs::path& path) {
    const std::string module = playtest_.chosenGame().id();
    if (!fs::exists(editor_.document().project().root())) {
        createProject(path, module);
        return;
    }
    const Document& document = editor_.document();
    const bool hasMod = document.needsBuild() || fs::exists(document.modFolder());
    editor_.keepView();
    use(document.project().copyTo(path), module);
    if (hasMod) {
        editor_.document().noteOutdated();
    }
    editor_.document().setGame(module);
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
    if (!editor_.document().isOpen() && !editor_.document().unsaved() &&
        !editor_.document().needsBuild()) {
        feed_.say("There is nothing to save yet");
        return;
    }
    liveMod_.save();
    editor_.keepView();
    if (const std::string game = playtest_.chosenGame().id();
        playtest_.missingGame().empty() && editor_.document().project().info().game != game) {
        editor_.document().setGame(game);
    }
    noteRecent();
    const Document& document = editor_.document();
    const fs::path made = document.place() != nullptr ? document.mapFolder() : document.modFolder();
    feed_.say(document.isWriting()
                  ? "Saved. The game's files are still being written to " + made.string()
                  : "Saved, your changes are in " + made.string());
}

void Session::requireBuilt() {
    editor_.document().finishWrites();
    if (editor_.document().needsBuild()) {
        stagekit::fail(
            "The last save did not finish, so there is nothing whole to export. Save "
            "again first");
    }
}

void Session::exportMod(const fs::path& file) {
    requireBuilt();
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
        recovery_.leave();
    }
}

void Session::takeBack() {
    recovery_.takeBack();
    feed_.setLoading(!editor_.document().isOpen());
}

bool Session::mayLeave(const json& in) { return !editor_.document().unsaved() || isSettled(in); }

bool Session::mayExport(const json& in) {
    const Document& document = editor_.document();
    return (!document.unsaved() && !document.needsBuild()) || isSettled(in);
}

bool Session::isSettled(const json& in) {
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

json Session::recentProjects() const {
    json out = json::array();
    for (const fs::path& path : recent_.paths()) {
        json project{{"name", path.stem().string()},
                     {"path", path.string()},
                     {"there", fs::exists(path)},
                     {"module", ""},
                     {"problem", ""}};
        try {
            if (fs::exists(path)) {
                project["module"] = moduleOf(editor_.document().project().at(path));
            }
        } catch (const std::exception& error) {
            project["problem"] = error.what();
        }
        out.push_back(std::move(project));
    }
    return out;
}

void Session::lookAgain() {
    if (!modules_.anyMissing()) {
        return;
    }
    const stagekit::IGame& game = playtest_.chosenGame();
    const bool wasMissing = modules_.isMissing(game.id());
    modules_.read();
    if (!wasMissing || modules_.isMissing(game.id())) {
        return;
    }
    editor_.document().useGame(game);
    feed_.say("The files of " + game.title() + " are here again");
    if (!asking_ && editor_.scene().stage().empty() && openLast()) {
        feed_.setLoading(true);
    }
}

void Session::tryAgain() {
    lookAgain();
    if (modules_.anyMissing()) {
        feed_.say("The files are still not there", true);
    }
}

void Session::showStart(StartStep step) const {
    modules_.read();
    json projects = recentProjects();
    std::string last = recent_.module();
    if (last.empty() && !projects.empty()) {
        last = projects.front().at("module").get<std::string>();
    }
    json out{{"type", "start"},
             {"open", true},
             {"step", step == StartStep::Modules ? "modules" : "projects"},
             {"first", asking_},
             {"last", std::move(last)},
             {"projects", std::move(projects)},
             {"asks", nullptr}};
    if (asked_) {
        out["asks"] = {
            {"name", asked_->name}, {"path", asked_->path.string()}, {"module", asked_->module}};
    }
    feed_.send(out);
}

json Session::modules() const {
    return {{"type", "modules"}, {"modules", modulesList(modules_, playtest_)}};
}

void Session::closeStart() {
    if (!asking_) {
        asked_.reset();
        feed_.send({{"type", "start"}, {"open", false}});
    }
}

void Session::start() {
    stage_.clear();
    feed_.start();
    if (asking_) {
        modules_.read();
        const bool hasOneGame = !asked_ && modules_.list().size() == 1;
        showStart(hasOneGame ? StartStep::Projects : StartStep::Modules);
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
          playtest_.gameProblem(), recovery_.problem()}) {
        if (!problem.empty()) {
            feed_.say(problem, true);
        }
    }
}

}  // namespace stageforge
