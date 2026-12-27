#include "play/playtest.hpp"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <utility>

#include "stagekit/utility/angles.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {

using nlohmann::json;
namespace fs = std::filesystem;
namespace {

constexpr std::string_view kSettings = "play.json";
constexpr float kEyeHeight = 200;
constexpr float kLookHeight = 130;
constexpr float kEyeDistance = 400;

stagekit::StartPlace toPlace(const std::string& stage, const StartPoint& from) {
    const stagekit::Vec3 up{0, 1, 0};
    return {.stage = stage,
            .room = from.room,
            .layer = from.layer,
            .position = from.position,
            .angle = stagekit::headingOf(from.facing),
            .camera = {.eye = from.position + up * kEyeHeight - from.facing * kEyeDistance,
                       .target = from.position + up * kLookHeight},
            .hour = from.hour,
            .memory = {},
            .bits = from.bits};
}

ModFiles filesOf(const stagekit::Mod& mod) {
    ModFiles out{
        .overrides = mod.overrides,
        .sounds = mod.sounds,
        .gameSounds = mod.gameSounds,
        .ownSounds = mod.ownSounds,
        .scripts = {mod.actorScripts, mod.modules, {}, mod.shaders, mod.itemUses, mod.systems},
        .menu = mod.menu,
        .items = mod.items,
        .missions = mod.missions,
        .itemPictures = mod.itemPictures};
    for (const stagekit::StageMod& stage : mod.stages) {
        for (const auto& [path, data] : stage.overrides) {
            out.overrides.insert_or_assign(path, data);
        }
        if (!stage.scripts.empty()) {
            out.scripts.stages[stage.stage] = {stage.scripts, stage.placed};
        }
    }
    return out;
}

fs::path defaultProgram(const stagekit::IFramework& framework) {
    for (const fs::path& path : framework.defaultPaths()) {
        try {
            if (fs::exists(path)) {
                return framework.findProgram(path);
            }
        } catch (const stagekit::Error& error) {
            std::cerr << error.what() << '\n';
        }
    }
    return {};
}

void writeSettings(const fs::path& folder, const json& settings) {
    fs::create_directories(folder);
    stagekit::replaceText(folder / kSettings, settings.dump(2) + "\n");
}

}  // namespace

Playtest::Playtest(stagekit::Frameworks frameworks, PlayPaths paths)
    : frameworks_(std::move(frameworks)),
      paths_(std::move(paths)),
      project_(paths_.data / "play"),
      framework_(frameworks_.at(0).get()),
      saves_(paths_.data / "saves.json", paths_.bundledSaves) {
    readSettings();
}

void Playtest::setProject(const fs::path& folder) {
    project_ = folder;
    readSettings();
    ++revision_;
}

void Playtest::readSettings() {
    const fs::path own = project_ / kSettings;
    const fs::path file = fs::is_regular_file(own) ? own : paths_.data / kSettings;
    try {
        read(file);
    } catch (const std::exception& error) {
        programs_.clear();
        std::cerr << file.string() << ": " << error.what() << '\n';
    }
    readGame();
}

fs::path Playtest::program() const {
    if (!paths_.program.empty()) {
        return framework_->findProgram(paths_.program);
    }
    const auto known = programs_.find(framework_->id());
    if (known != programs_.end() && fs::is_regular_file(known->second)) {
        return known->second;
    }
    return defaultProgram(*framework_);
}

void Playtest::setFramework(const std::string& id) {
    const auto found = std::ranges::find(frameworks_, id, &stagekit::IFramework::id);
    if (found == frameworks_.end()) {
        stagekit::fail("there is no framework called {}", id);
    }
    framework_ = found->get();
    readGame();
    ++revision_;
    write();
}

void Playtest::addMod(const fs::path& folder) {
    static_cast<void>(framework_->readMod(folder));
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
    return framework_->readModOptions(home(), folder);
}

void Playtest::setModOption(const fs::path& folder, const std::string& id,
                            const stagekit::OptionValue& value) {
    framework_->setModOption(home(), folder, id, value);
    otherMods_.noteOptions();
}

void Playtest::resetModOptions(const fs::path& folder) {
    framework_->resetModOptions(home(), folder);
    otherMods_.noteOptions();
}

void Playtest::setRestartOnChange(bool on) {
    otherMods_.setRestartsGame(on);
    write();
}

void Playtest::setProgram(const fs::path& chosen) {
    programs_[framework_->id()] = framework_->findProgram(chosen).string();
    paths_.program.clear();
    readGame();
    ++revision_;
    write();
}

void Playtest::start(stagekit::Mod mod, const std::string& stage, const StartPoint& from,
                     const fs::path& program) {
    launch(std::move(mod), toPlace(stage, from), program);
}

void Playtest::launch(stagekit::Mod mod, stagekit::StartPlace place, const fs::path& program) {
    mod = flow_.prepare(std::move(mod));
    held_ = filesOf(mod);
    packs_ = mod.texturePacks;
    otherMods_.noteLoaded(*framework_);
    game_.start(*framework_, {.mod = std::move(mod),
                              .otherMods = otherMods_.inUse(),
                              .start = std::move(place),
                              .program = program,
                              .disc = paths_.disc,
                              .home = home(),
                              .gameFiles = gameFiles(),
                              .save = saves_.chosen(),
                              .link = &link_});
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

void Playtest::restart(stagekit::Mod mod, const StartPoint& from) {
    if (std::exchange(restarting_, true)) {
        return;
    }
    stagekit::StartPlace place = toPlace(link_.game().stage, from);
    link_.readMemory([this, mod = std::move(mod), place = std::move(place)](
                         bool failed, const std::string& answer) mutable {
        restarting_ = false;
        if (failed) {
            game_.addProblem("The game was not restarted, it did not hand over its memory");
            return;
        }
        place.memory = answer;
        launch(std::move(mod), std::move(place), program());
    });
}

void Playtest::update() {
    game_.update();
    link_.update();
    const bool isStopped = game_.state() == GameProcess::State::Stopped;
    if (!std::exchange(wasStopped_, isStopped) && isStopped) {
        link_.disconnect();
    }
    if (game_.state() == GameProcess::State::Playing) {
        otherMods_.watch(*framework_);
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

void Playtest::readGame() {
    saves_.use(*framework_, program());
    readOptions();
}

void Playtest::readOptions() {
    options_ = framework_->readOptions({program(), home()});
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
    framework_->setOption({program(), home()}, id, value);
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

std::vector<stagekit::LogLine> Playtest::takeLines() {
    std::vector<stagekit::LogLine> lines = game_.takeLines();
    std::ranges::move(std::exchange(answers_, {}), std::back_inserter(lines));
    return lines;
}

void Playtest::refresh(stagekit::Mod mod) {
    if (game_.state() == GameProcess::State::Playing) {
        mod = flow_.prepare(std::move(mod));
        framework_->refresh(mod, home());
        held_ = filesOf(mod);
        if (packs_ != mod.texturePacks) {
            packs_ = mod.texturePacks;
            link_.reloadTextures();
        }
    }
}

bool Playtest::holdsOverrides(const stagekit::Mod& mod) const {
    return held_.overrides == filesOf(mod).overrides;
}

bool Playtest::holds(const stagekit::Mod& mod) {
    return held_ == filesOf(flow_.prepare(mod)) && packs_ == mod.texturePacks;
}

void Playtest::read(const fs::path& file) {
    otherMods_.set({}, false);
    if (!fs::is_regular_file(file)) {
        return;
    }
    const json in = json::parse(stagekit::readText(file));
    programs_ = in.at("programs").get<std::map<std::string, std::string>>();
    const auto found = std::ranges::find(frameworks_, in.at("framework").get<std::string>(),
                                         &stagekit::IFramework::id);
    if (found != frameworks_.end()) {
        framework_ = found->get();
    }
    std::vector<OtherMod> mods;
    for (const auto& [key, on] : {std::pair("mods", true), std::pair("modsOff", false)}) {
        for (const auto& folder : in.value(key, std::vector<std::string>())) {
            mods.push_back({folder, on});
        }
    }
    otherMods_.set(std::move(mods), in.value("restartOnChange", false));
}

void Playtest::write() const {
    json out{{"framework", framework_->id()}, {"programs", programs_}};
    writeSettings(paths_.data, out);
    out["mods"] = out["modsOff"] = json::array();
    for (const auto& [folder, on] : otherMods_.list()) {
        out[on ? "mods" : "modsOff"].push_back(folder.string());
    }
    out["restartOnChange"] = otherMods_.restartsGame();
    writeSettings(project_, out);
}

}  // namespace stageforge
