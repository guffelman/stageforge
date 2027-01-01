#include "play/playtest.hpp"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <utility>

#include "play/play_settings.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"

namespace stageforge {

using nlohmann::json;
namespace fs = std::filesystem;
namespace {

fs::path defaultProgram(const stagekit::ILauncher& launcher) {
    for (const fs::path& path : launcher.defaultPaths()) {
        try {
            if (fs::exists(path)) {
                return launcher.findProgram(path);
            }
        } catch (const stagekit::Error& error) {
            std::cerr << error.what() << '\n';
        }
    }
    return {};
}

const stagekit::IGame* firstOf(const stagekit::Games& games) {
    if (games.empty()) {
        stagekit::fail("no plugin brings a game, install stageforge again");
    }
    return games.front().get();
}

void writeSettings(const fs::path& folder, const json& settings) {
    fs::create_directories(folder);
    stagekit::replaceText(folder / kPlaySettings, settings.dump(2) + "\n");
}

}  // namespace

Playtest::Playtest(stagekit::Games games, PlayPaths paths, std::function<void()> wake)
    : games_(std::move(games)),
      paths_(std::move(paths)),
      project_(paths_.data / "play"),
      chosen_(firstOf(games_)),
      wanted_(chosen_->id()),
      saves_(paths_.data / "saves.json", paths_.bundledSaves),
      running_(std::move(wake)),
      photos_(paths_.testPhotos) {
    readSettings();
}

void Playtest::setProject(const fs::path& folder) {
    project_ = folder;
    readSettings();
    ++revision_;
}

void Playtest::readChoices() {
    const fs::path file = paths_.data / kPlaySettings;
    programs_.clear();
    disc_.clear();
    if (!fs::is_regular_file(file)) {
        return;
    }
    try {
        const json in = stagekit::parseJson(stagekit::readText(file));
        disc_ = in.value("disc", std::string());
        programs_ = in.at("programs").get<std::map<std::string, std::string>>();
    } catch (const std::exception& error) {
        std::cerr << file.string() << ": " << error.what() << '\n';
    }
}

void Playtest::readSettings() {
    readChoices();
    const fs::path own = project_ / kPlaySettings;
    const fs::path file = fs::is_regular_file(own) ? own : paths_.data / kPlaySettings;
    const stagekit::IGame* before = chosen_;
    try {
        read(file);
    } catch (const std::exception& error) {
        std::cerr << file.string() << ": " << error.what() << '\n';
    }
    if (chosen_ != before) {
        running_.disconnect();
    }
    readGame();
}

fs::path Playtest::program() const {
    const stagekit::ILauncher* launcher = chosen_->launcher();
    if (launcher == nullptr) {
        return {};
    }
    if (!paths_.program.empty()) {
        return launcher->findProgram(paths_.program);
    }
    const auto known = programs_.find(chosen_->id());
    if (known != programs_.end() && fs::is_regular_file(known->second)) {
        return known->second;
    }
    return defaultProgram(*launcher);
}

const stagekit::IGame& Playtest::game(const std::string& id) const {
    const auto found = std::ranges::find(games_, id, &stagekit::IGame::id);
    if (found == games_.end()) {
        stagekit::fail("there is no game called {}", id);
    }
    return **found;
}

bool Playtest::hasGame(const std::string& id) const {
    return std::ranges::find(games_, id, &stagekit::IGame::id) != games_.end();
}

void Playtest::chooseGame(const std::string& id) {
    chosen_ = &game(id);
    running_.disconnect();
    wanted_ = id;
    readGame();
    ++revision_;
    writeChoice([&](json& choices) { choices["framework"] = id; });
    write();
}

std::string Playtest::missingGame() const {
    return wanted_ == chosen_->id()
               ? std::string()
               : "This project was played with " + wanted_ + ", and its plugin is not here";
}

void Playtest::addMod(const fs::path& folder) {
    static_cast<void>(stagekit::required(chosen_->mods(), *chosen_).readMod(folder));
    otherMods_.add(fs::absolute(folder).lexically_normal());
    write();
}

void Playtest::removeMod(const fs::path& folder) {
    otherMods_.remove(folder);
    write();
}

void Playtest::setModOn(const fs::path& folder, bool on) {
    otherMods_.setOn(folder, on);
    write();
}

stagekit::GameOptions Playtest::modOptions(const fs::path& folder) const {
    const stagekit::IGameOptions* options = chosen_->options();
    return options != nullptr ? options->readModOptions(home(), folder) : stagekit::GameOptions();
}

void Playtest::setModOption(const fs::path& folder, const std::string& id,
                            const stagekit::OptionValue& value) {
    stagekit::required(chosen_->options(), *chosen_).setModOption(home(), folder, id, value);
    otherMods_.noteOptions();
}

void Playtest::resetModOptions(const fs::path& folder) {
    stagekit::required(chosen_->options(), *chosen_).resetModOptions(home(), folder);
    otherMods_.noteOptions();
}

void Playtest::setRestartOnChange(bool on) {
    otherMods_.setRestartsGame(on);
    write();
}

void Playtest::setProgram(const fs::path& chosen) {
    const std::string found =
        stagekit::required(chosen_->launcher(), *chosen_).findProgram(chosen).string();
    programs_[chosen_->id()] = found;
    paths_.program.clear();
    readGame();
    ++revision_;
    writeChoice([&](json& choices) { choices["programs"][chosen_->id()] = found; });
}

void Playtest::setDisc(const fs::path& chosen) {
    disc_ = chosen;
    paths_.disc.clear();
    ++revision_;
    writeChoice([&](json& choices) { choices["disc"] = chosen.string(); });
}

bool Playtest::needsDisc() const {
    if (!usesDisc()) {
        return false;
    }
    return disc().empty() ? !fs::is_directory(gameFiles()) : !fs::exists(disc());
}

void Playtest::start(const stagekit::IMod& mod, const std::string& stage, const StartPoint& from,
                     const fs::path& program, const fs::path& changedMaps) {
    changedMaps_ = changedMaps;
    launch(mod, toPlace(stage, from), program);
}

std::shared_ptr<const stagekit::IMod> Playtest::watched(const stagekit::IMod& mod) {
    std::shared_ptr<stagekit::IMod> out = mod.copy();
    flow_.prepare(*out);
    return out;
}

void Playtest::launch(const stagekit::IMod& mod, stagekit::StartPlace place,
                      const fs::path& program) {
    held_ = watched(mod);
    otherMods_.noteLoaded(*chosen_);
    game_.start(*chosen_, {.mod = held_,
                           .otherMods = otherMods_.inUse(),
                           .start = std::move(place),
                           .program = program,
                           .disc = disc(),
                           .home = home(),
                           .gameFiles = gameFiles(),
                           .projectFiles = changedMaps_,
                           .save = saves_.chosen(),
                           .link = &link_});
    ++launches_;
}

void Playtest::move(const std::string& stage, const StartPoint& to) {
    if (game_.state() != GameProcess::State::Playing || !link_.connected()) {
        stagekit::fail("the game is not connected yet");
    }
    link_.go(toPlace(stage, to));
}

void Playtest::requireConnected(std::string_view what) const {
    if (!link_.connected()) {
        stagekit::fail("{}, press Play first", what);
    }
}

void Playtest::restart(const stagekit::IMod& mod, const StartPoint& from,
                       const fs::path& changedMaps) {
    if (std::exchange(restarting_, true)) {
        return;
    }
    changedMaps_ = changedMaps;
    stagekit::StartPlace place = toPlace(link_.game().stage, from);
    link_.readMemory([this, mod = std::shared_ptr<const stagekit::IMod>(mod.copy()),
                      place = std::move(place)](bool failed, const std::string& answer) mutable {
        restarting_ = false;
        if (failed) {
            game_.addProblem("The game was not restarted, it did not hand over its memory");
            return;
        }
        place.memory = answer;
        launch(*mod, std::move(place), program());
    });
}

void Playtest::update() {
    game_.update();
    link_.update();
    photos_.update(link_.suite(), game_.id());
    const bool isStopped = game_.state() == GameProcess::State::Stopped;
    if (!std::exchange(wasStopped_, isStopped) && isStopped) {
        link_.disconnect();
        running_.disconnect();
    }
    updateRunning();
    if (game_.state() == GameProcess::State::Playing) {
        otherMods_.watch(*chosen_);
    }
    if (std::exchange(wasConnected_, link_.connected()) && !wasConnected_) {
        readOptions();
    }
    if (std::exchange(visits_, link_.visits()) != link_.visits()) {
        game_.noteArrival();
    }
    for (const std::string& problem : link_.takeProblems()) {
        game_.addProblem(problem);
    }
}

void Playtest::updateRunning() {
    const bool isPlaying = game_.state() == GameProcess::State::Playing;
    if (!std::exchange(wasPlaying_, isPlaying) && isPlaying && chosen_->running() != nullptr) {
        connect();
    }
    running_.update();
    for (const std::string& problem : running_.takeProblems()) {
        game_.addProblem(problem);
    }
}

void Playtest::readGame() {
    gameProblem_.clear();
    try {
        saves_.use(*chosen_, program());
        readOptions();
    } catch (const std::exception& error) {
        options_ = {};
        ++optionReads_;
        gameProblem_ = chosen_->title() + ": " + error.what();
    }
}

void Playtest::readOptions() {
    const stagekit::IGameOptions* options = chosen_->options();
    options_ =
        options != nullptr ? options->readOptions({program(), home()}) : stagekit::GameOptions();
    ++optionReads_;
}

const stagekit::GameOptions& Playtest::options() const {
    return link_.game().options ? *link_.game().options : options_;
}

unsigned Playtest::optionsRevision() const { return optionReads_ + link_.optionsHeard(); }

void Playtest::setOption(const std::string& id, const stagekit::OptionValue& value) {
    if (link_.connected()) {
        link_.setOption(id, value);
        return;
    }
    stagekit::required(chosen_->options(), *chosen_).setOption({program(), home()}, id, value);
    readOptions();
}

void Playtest::runCode(const std::string& code) {
    answers_.push_back({.source = stagekit::LogLine::Source::Command, .text = "> " + code});
    if (!link_.connected()) {
        answers_.push_back({.source = stagekit::LogLine::Source::Command,
                            .level = stagekit::LogLine::Level::Error,
                            .text = "the game is not connected, press Play first"});
        return;
    }
    link_.runCode(code, [this](bool failed, const std::string& text) {
        if (!text.empty()) {
            answers_.push_back(
                {.source = stagekit::LogLine::Source::Command,
                 .level = failed ? stagekit::LogLine::Level::Error : stagekit::LogLine::Level::Info,
                 .text = text});
        }
    });
}

void Playtest::note(const std::string& text) {
    answers_.push_back({.source = stagekit::LogLine::Source::Engine,
                        .level = stagekit::LogLine::Level::Warning,
                        .text = text});
}

std::vector<stagekit::LogLine> Playtest::takeLines() {
    std::vector<stagekit::LogLine> lines = game_.takeLines();
    std::ranges::move(std::exchange(answers_, {}), std::back_inserter(lines));
    return lines;
}

void Playtest::connect() {
    if (const stagekit::IRunningGames* games = chosen_->running()) {
        running_.connect(*games, program());
        return;
    }
    stagekit::required(chosen_->launcher(), *chosen_).installLink(link_, program());
}

void Playtest::refresh(const stagekit::IMod& mod) {
    if (game_.state() != GameProcess::State::Playing) {
        return;
    }
    const bool newTextures = changeTo(mod).textures;
    std::shared_ptr<const stagekit::IMod> next = watched(mod);
    stagekit::required(chosen_->launcher(), *chosen_).refresh(*next, home());
    held_ = std::move(next);
    if (newTextures) {
        link_.reloadTextures();
    }
}

stagekit::ModChange Playtest::changeTo(const stagekit::IMod& mod) {
    return held_ ? watched(mod)->changedFrom(*held_)
                 : stagekit::ModChange{.any = true, .files = true, .textures = true};
}

void Playtest::read(const fs::path& file) {
    otherMods_.set({}, false);
    if (!fs::is_regular_file(file)) {
        return;
    }
    const json in = stagekit::parseJson(stagekit::readText(file));
    const auto found =
        std::ranges::find(games_, in.at("framework").get<std::string>(), &stagekit::IGame::id);
    wanted_ = in.at("framework").get<std::string>();
    chosen_ = found != games_.end() ? found->get() : games_.front().get();
    std::vector<OtherMod> mods;
    for (const auto& [key, on] : {std::pair("mods", true), std::pair("modsOff", false)}) {
        for (const auto& folder : in.value(key, std::vector<std::string>())) {
            mods.push_back({folder, on});
        }
    }
    otherMods_.set(std::move(mods), in.value("restartOnChange", false));
}

void Playtest::writeChoice(const std::function<void(json& choices)>& change) const {
    const fs::path file = paths_.data / kPlaySettings;
    json choices{{"framework", wanted_}, {"programs", programs_}, {"disc", disc_.string()}};
    if (fs::is_regular_file(file)) {
        try {
            choices.update(stagekit::parseJson(stagekit::readText(file)));
        } catch (const std::exception& error) {
            std::cerr << file.string() << ": " << error.what() << '\n';
        }
    }
    change(choices);
    writeSettings(paths_.data, choices);
}

void Playtest::write() const {
    json out{{"framework", wanted_}};
    out["mods"] = out["modsOff"] = json::array();
    for (const auto& [folder, on] : otherMods_.list()) {
        out[on ? "mods" : "modsOff"].push_back(folder.string());
    }
    out["restartOnChange"] = otherMods_.restartsGame();
    writeSettings(project_, out);
}

}  // namespace stageforge
